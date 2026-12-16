#pragma once

// The SDK tests only compile the probes. D2RLoader's server tests give the definitions when they build and run a probe.
void ReportCheck(const char* name, bool passed, const char* detail);
void ReportEnd();
