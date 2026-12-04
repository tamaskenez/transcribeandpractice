#include "AppImpl.h"
#include "app_interface/UI.h"

SessionUI* AppImpl::get_sui(SessionId id)
{
    auto* session = get_session(id);
    return session ? &session->sui : nullptr;
}

Session* AppImpl::get_session(SessionId id)
{
    auto it = sessions.find(id);
    if (it != sessions.end()) {
        return &it->second;
    }
    assert(false);
    return nullptr;
}
