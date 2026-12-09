#include "wand.h"

#include <cstring>

#include "config.h"
#include "show.h"
#include "signs.h"

static Settings checked(const Settings& saved, const uint8_t mac[6]) {
  Settings s = saved;
  if (s.effect >= EFFECT_COUNT) s.effect = 0;
  if (!s.colourChosen || s.colourIndex >= PALETTE_SIZE) {
    s.colourIndex = defaultColourIndex(mac);
    s.colourChosen = false;
  }
  if (s.name < 'A' || s.name > 'Z') s.name = 0;
  if (s.star >= STAR_CHOICES) s.star = STAR_AS_EFFECT;
  return s;
}

Wand::Wand(const Settings& saved, const uint8_t mac[6])
    : settings_(checked(saved, mac)), sync_(mac, checked(saved, mac).effect, saved.solo) {
  memcpy(mac_, mac, 6);
  pulseId_ = (uint16_t)(mac[4] << 8 | mac[5]);
  startEffect();
}

void Wand::startEffect() {
  starts_++;
  EFFECTS[settings_.effect]->reset((uint32_t)(mac_[3] << 16 | mac_[4] << 8 | mac_[5]) ^ (starts_ * 2654435761u));
}

// Goes to another effect, softly: the fade starts from the effect just left,
// also when one was still running.
void Wand::changeEffect(uint8_t to, uint32_t nowMs) {
  if (to != settings_.effect) {
    fading_ = true;
    fadeFrom_ = (int8_t)settings_.effect;
    fadeStartMs_ = nowMs;
  }
  settings_.effect = to;
  startEffect();
  changed_ = true;
}

void Wand::renderEffect(const EffectInput& in, uint32_t nowMs, WandOutputs& out) {
  const Rgb glow = dim(ownColour(), 128);
  out.star.fill({glow.r, glow.g, glow.b, 0});
  EFFECTS[settings_.effect]->render(in, out.frame, out.star);
  for (Rgbw& l : out.star.led) l = starInColour(l, settings_.star);
  if (!fading_) return;
  const uint32_t elapsed = nowMs - fadeStartMs_;
  if (elapsed >= FADE_MS) {
    fading_ = false;
    return;
  }
  out.fadeMix = (uint8_t)(255 * elapsed / FADE_MS);
  if (fadeFrom_ == FROM_BLACK) {
    out.fadeFrame.fill({0, 0, 0});
    out.fadeStar.fill({0, 0, 0, 0});
  } else {
    out.fadeStar.fill({glow.r, glow.g, glow.b, 0});
    EFFECTS[fadeFrom_]->render(in, out.fadeFrame, out.fadeStar);
    for (Rgbw& l : out.fadeStar.led) l = starInColour(l, settings_.star);
  }
}

void Wand::setSolo(bool solo, uint32_t nowMs) {
  sync_.setSolo(solo);
  settings_.solo = solo;
  signOn_ = true;
  signStartMs_ = nowMs;
  changed_ = true;
}

void Wand::onReceived(const Received& r, uint32_t nowMs, bool dark) {
  switch (r.msg.type) {
    case MsgType::Heartbeat:
      if (r.msg.heartbeat.effect >= EFFECT_COUNT) return;
      if (sync_.onHeartbeat(r.from, r.msg.heartbeat, nowMs)) changeEffect(sync_.effect(), nowMs);
      return;
    case MsgType::Pulse:
      if (seen_.isNew(r.from, r.msg.pulse.id, nowMs)) pulses_.start(r.msg.pulse.colour, nowMs);
      return;
    case MsgType::Command:
      if (!isForAll(r.msg.command.target) && !sameAddress(r.msg.command.target, mac_)) return;
      if (!seen_.isNew(r.from, r.msg.command.id, nowMs)) return;
      onCommand(r.msg.command, nowMs, dark);
      return;
    case MsgType::State:
      light_ = r.msg.state.light;
      if (autoMinutes_ != r.msg.state.autoMinutes) {
        autoMinutes_ = r.msg.state.autoMinutes;
        autoArmed_ = false;
      }
      haveState_ = true;
      lastStateMs_ = nowMs;
      return;
  }
}

// From the remote. It also reaches a wand that is solo: solo shuts out the
// sisters, not the parent. None of these touches the button.
void Wand::onCommand(const Command& c, uint32_t nowMs, bool dark) {
  switch (c.cmd) {
    case Cmd::SetEffect:
      if (dark || c.arg >= EFFECT_COUNT) return;
      // An effect for this wand alone: it leaves the group, or its sisters would follow.
      if (!isForAll(c.target) && !settings_.solo) {
        sync_.setSolo(true);
        settings_.solo = true;
        changed_ = true;
      }
      // The remote's list opens on the effect that is running: choosing it
      // must not start it again from black.
      if (c.arg == settings_.effect) return;
      sync_.localEffect(c.arg);
      changeEffect(c.arg, nowMs);
      return;
    case Cmd::Together:
      if (!dark && settings_.solo) setSolo(false, nowMs);
      return;
    case Cmd::SetSolo:
      if (!dark && c.arg <= 1 && settings_.solo != (c.arg == 1)) setSolo(c.arg == 1, nowMs);
      return;
    case Cmd::SetColour:
      if (c.arg >= PALETTE_SIZE) return;
      settings_.colourIndex = c.arg;
      settings_.colourChosen = true;
      changed_ = true;
      sync_.tellNow();  // so the remote's screen is right before the next press
      return;
    case Cmd::SetName:
      if (c.arg < 'A' || c.arg > 'Z') return;
      settings_.name = (char)c.arg;
      changed_ = true;
      sync_.tellNow();
      return;
    case Cmd::SetStar:
      if (c.arg >= STAR_CHOICES) return;
      settings_.star = c.arg;
      changed_ = true;
      sync_.tellNow();
      return;
    case Cmd::Find:
      if (dark) return;
      // Asked again while blinking: it blinks on in step, or the presses
      // themselves would make it flash faster.
      if (!finding_) findPhaseMs_ = nowMs;
      finding_ = true;
      findStartMs_ = nowMs;
      return;
    case Cmd::Show:
      if (dark) return;
      showing_ = true;
      showStartMs_ = nowMs;
      return;
  }
}

// Automatic change: the effect is taken from the clock, so wands that are
// together change at the same moment to the same effect. Only a clock that
// runs on into the next period changes it; in between the button has its
// way. After a jump of the clock (a wand joining her sisters, solo and back,
// lights off and on) the wand only starts counting again: she gets the
// group's effect from the heartbeats, and must not push "the effect of this
// period" on a group that a child has given another since.
void Wand::autoChange(uint32_t nowMs) {
  if (!autoMinutes_) return;
  const uint32_t clock = sync_.effectClock(nowMs);
  const uint32_t period = clock / (autoMinutes_ * 60000u);
  const bool ranOn = autoArmed_ && clock - autoClock_ < AUTO_JUMP_MS;  // backwards counts as a jump too
  const bool next = period == autoPeriod_ + 1;
  autoArmed_ = true;
  autoClock_ = clock;
  autoPeriod_ = period;
  if (!ranOn || !next) return;
  const uint8_t to = (uint8_t)(period % EFFECT_COUNT);
  if (to == settings_.effect) return;
  sync_.localEffect(to);
  changeEffect(to, nowMs);
}

void Wand::tick(const WandInputs& in, WandOutputs& out) {
  const uint32_t now = in.nowMs;
  const uint32_t dt = first_ ? 16 : now - lastMs_;
  if (first_) fadeStartMs_ = now;
  first_ = false;
  lastMs_ = now;
  changed_ = false;
  out.txCount = 0;

  // A reading under BATTERY_ABSENT_MV means there is no cell (running from USB).
  if (in.batteryMv >= (int32_t)BATTERY_ABSENT_MV) {
    batteryMv_ = in.batteryMv;
    battery_.update((uint16_t)(in.batteryMv > 65535 ? 65535 : in.batteryMv));
  }
  const bool dark = battery_.level() == BatteryLevel::Dark;

  for (uint8_t i = 0; i < in.rxCount; i++) onReceived(in.rx[i], now, dark);
  // The remote switched off, lost or out of range: a wand does not stay dim or dark.
  if (haveState_ && now - lastStateMs_ >= STATE_TIMEOUT_MS) {
    haveState_ = false;
    light_ = LIGHT_NORMAL;
  }
  if (!dark && !asleep_) autoChange(now);
  if (finding_ && now - findStartMs_ >= FIND_MS) finding_ = false;
  if (showing_ && now - showStartMs_ >= SHOW_MS) showing_ = false;

  const ButtonEvent event = button_.update(in.buttonDown, now);
  if (button_.bootHold()) pickMs_ = button_.heldMs(now);
  if (button_.heldMs(now) == 0) holdSwitchedMode_ = false;
  if (event == ButtonEvent::Off) {
    // The hold passed the long press on its way here. Put the mode back.
    if (holdSwitchedMode_) {
      setSolo(!settings_.solo, now);
      signOn_ = false;
    }
    asleep_ = true;
  }
  if (!dark) {
    if (event == ButtonEvent::Short) {
      sync_.localEffect((uint8_t)((settings_.effect + 1) % EFFECT_COUNT));
      changeEffect(sync_.effect(), now);
    }
    if (event == ButtonEvent::Long) {
      setSolo(!settings_.solo, now);
      holdSwitchedMode_ = true;
    }
    if (event == ButtonEvent::BootRelease) {
      settings_.colourIndex = (uint8_t)((pickMs_ / COLOUR_STEP_MS) % PALETTE_SIZE);
      settings_.colourChosen = true;
      changed_ = true;
    }
  }

  const bool picking = button_.bootHold() && !dark;
  if (in.motion.raise && !dark && !picking && !asleep_) {
    pulses_.start(ownColour(), now);
    pulseOut_ = {++pulseId_, ownColour()};
    pulseLeft_ = REPEATS;
    pulseNextMs_ = now;
  }

  // ---- what to show ----
  out.brightness = battery_.level() == BatteryLevel::Normal ? BRIGHTNESS_NORMAL : BRIGHTNESS_LOW;
  if (light_ == LIGHT_DIM && out.brightness > BRIGHTNESS_REMOTE_DIM) out.brightness = BRIGHTNESS_REMOTE_DIM;
  if (light_ == LIGHT_DARK) out.brightness = 0;

  out.sleep = asleep_;
  out.fadeMix = 255;
  if (asleep_) {
    out.frame.fill({0, 0, 0});
    out.star.fill({0, 0, 0, 0});
  } else if (dark) {
    // Only one dim red blink in the star: switch off and swap the cell.
    out.frame.fill({0, 0, 0});
    out.star.fill({0, 0, 0, 0});
    if (now % 1000 < 100) out.star.led[0] = {40, 0, 0, 0};
    out.brightness = 255;
  } else if (picking) {
    const Rgb c = paletteColour((uint8_t)((pickMs_ / COLOUR_STEP_MS) % PALETTE_SIZE));
    out.frame.fill(c);
    out.star.fill({c.r, c.g, c.b, 0});
  } else {
    if (signOn_ && now - signStartMs_ >= SIGN_MS) signOn_ = false;
    if (finding_) {
      // "Find it": the whole wand white, twice a second.
      const bool on = (now - findPhaseMs_) % FIND_BLINK_MS < FIND_BLINK_MS / 2;
      out.frame.fill(on ? Rgb{255, 255, 255} : Rgb{0, 0, 0});
      out.star.fill(on ? Rgbw{0, 0, 0, 255} : Rgbw{0, 0, 0, 0});
      // Seen even when the remote has the light on "dark": it was asked for.
      if (out.brightness < BRIGHTNESS_REMOTE_DIM) out.brightness = BRIGHTNESS_REMOTE_DIM;
    } else if (signOn_) {
      if (settings_.solo) renderSoloSign(now - signStartMs_, out.frame);
      else renderTogetherSign(now - signStartMs_, out.frame);
      const Rgb glow = dim(ownColour(), 128);
      out.star.fill({glow.r, glow.g, glow.b, 0});
    } else {
      const EffectInput ei = {sync_.effectClock(now), dt,                    in.motion,
                              ownColour(),            sync_.wandCount(now), sync_.wandIndex(now)};
      renderEffect(ei, now, out);
      if (showing_) {
        const uint8_t index = sync_.everyoneIndex(now, settings_.name), count = sync_.everyoneCount(now);
        renderShow(now - showStartMs_, index, count, out.frame, out.star);
        if (out.fadeMix < 255) renderShow(now - showStartMs_, index, count, out.fadeFrame, out.fadeStar);
      }
    }
    // Pulses and the battery warning are not faded: they go on both pictures.
    const bool fading = out.fadeMix < 255;
    if (fading) pulses_.render(now, out.fadeFrame, out.fadeStar);
    pulses_.render(now, out.frame, out.star);
    if (battery_.level() == BatteryLevel::Warn) {
      const Rgbw warn = now % 1000 < 500 ? Rgbw{255, 0, 0, 0} : Rgbw{0, 0, 0, 0};
      out.star.fill(warn);
      if (fading) out.fadeStar.fill(warn);
    }
  }

  // ---- what to send ----
  if (sync_.heartbeatDue(now)) {
    Message& m = out.tx[out.txCount++];
    m.type = MsgType::Heartbeat;
    m.heartbeat = {settings_.solo,
                   sync_.sharedClock(now),
                   settings_.effect,
                   sync_.change(),
                   (uint8_t)(batteryMv_ < 0 ? 100 : batteryPercent((uint16_t)batteryMv_)),
                   settings_.colourIndex,
                   light_,
                   settings_.name,
                   autoMinutes_,
                   settings_.star};
  }
  if (pulseLeft_ && (int32_t)(now - pulseNextMs_) >= 0) {
    Message& m = out.tx[out.txCount++];
    m.type = MsgType::Pulse;
    m.pulse = pulseOut_;
    pulseLeft_--;
    pulseNextMs_ = now + REPEAT_GAP_MS;
  }
  out.settingsChanged = changed_;
}
