#pragma once
#include <chrono>
#include "Arduino.h"
extern uint32_t cutAt; extern void (*cutFn)();
namespace mbed { struct Timeout { void attach(void (*f)(), std::chrono::milliseconds d) { cutFn = f; cutAt = t_ms + (uint32_t)d.count(); } void detach() { cutFn = nullptr; } }; }
