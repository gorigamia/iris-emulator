#pragma once

// Time in seconds. Drop long stalls instead of replaying a backlog of frames.
class FrameClock {
    double next = 0;
public:
    void reset(double now) { next = now; }
    template<class Step>
    int advance(double now, Step step) {
        if (now - next > 0.05) next = now;
        int count = 0;
        while (now >= next && count < 3) {
            next += step();
            ++count;
        }
        if (now >= next) next = now;
        return count;
    }
};
