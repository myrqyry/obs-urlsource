#pragma once
#include <string>
namespace urlsource {
class WorkerState;
void registerSnapshot(const std::string &uuid,WorkerState *state);
void unregisterSnapshot(const std::string &uuid,WorkerState *state);
}
