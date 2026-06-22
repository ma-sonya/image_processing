#pragma once

struct ScopeTimer {
public:
    ScopeTimer();
    ScopeTimer(const char* title);
    ~ScopeTimer();

private:
    struct pImpl;
    pImpl* _pImpl;
};
