#ifndef __INTELLISENSE__

template<class T>
T::parent AllocationLoader::createAllocation(const T& info, const Semaphore* semaphore) {
    typename T::parent allocation = typename T::parent(info, allocator);
    
    if (allocation.isHostCoherent()) {
        return allocation;
    }

    updateAllocation(allocation, info.data, semaphore);

    return allocation;
}

#endif