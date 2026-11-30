#include "AppImpl.h"

SessionUI* AppImpl::get_sui(SessionId id)
{
    auto it = sessions.find(id);
    if (it != sessions.end()) {
        return &it->second.sui;
    }
    assert(false);
    return nullptr;
}
