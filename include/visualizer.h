#ifndef VISUALIZER_H
#define VISUALIZER_H

#include "cache.h"
#include <vector>

namespace market_data {

class Visualizer {
public:
    Visualizer(LockFreeSymbolCache& cache);
    
    void update_display();
    void process_user_input();

private:
    LockFreeSymbolCache& cache_;
};

}
#endif
