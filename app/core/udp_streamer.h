#pragma once
#include "app_state.h"

bool InitUdpStreamer();
void ShutdownUdpStreamer();
void SendSkeletonTelemetryUdp(const AppState& state, int port);