#ifndef __INTELLISENSE__

template<class T>
T::parent AllocationLoader::createAllocation(const T& info, const Semaphore* semaphore, Priority priority) {
    typename T::parent allocation = typename T::parent(info, allocator);
    
    if (allocation.isHostVisible()) {
        return allocation;
    }

    updateAllocation(allocation, info.data, semaphore, priority);

    return allocation;
}

#endif