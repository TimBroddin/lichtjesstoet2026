// The main remote's screen: draws the facts RemoteModel::view hands over.
#pragma once
#include "remote_model.h"

void drawBegin();
// `ownCellPct` is the remote's own cell, or negative when it is not known.
void drawScreen(const RemoteView& v, int ownCellPct);
