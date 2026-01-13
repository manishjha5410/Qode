#include "../../include/memory_pool.h"
#include <cstdlib>
#include <stdexcept>

namespace market_data {

MemoryPool::MemoryPool(size_t block_size, size_t block_count) 
    : block_size_(block_size < sizeof(Block) ? sizeof(Block) : block_size), 
      block_count_(block_count), 
      free_list_(nullptr) {
    
    memory_chunk_ = std::malloc(block_size_ * block_count_);
    if (!memory_chunk_) {
        throw std::runtime_error("Failed to allocate memory pool");
    }

    char* ptr = static_cast<char*>(memory_chunk_);
    for (size_t i = 0; i < block_count_; ++i) {
        Block* block = reinterpret_cast<Block*>(ptr + i * block_size_);
        block->next = free_list_;
        free_list_ = block;
    }
}

MemoryPool::~MemoryPool() {
    std::free(memory_chunk_);
}

void* MemoryPool::allocate() {
    if (!free_list_) {
        return nullptr;
    }
    Block* block = free_list_;
    free_list_ = block->next;
    return block;
}

void MemoryPool::deallocate(void* ptr) {
    if (!ptr) return;
    Block* block = static_cast<Block*>(ptr);
    block->next = free_list_;
    free_list_ = block;
}

}