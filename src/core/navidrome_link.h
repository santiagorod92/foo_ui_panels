#pragma once
#include "navidrome_library_api.h"
#include <cstring>

namespace pui {

inline bool media_library_has_navidrome() {
    struct Finder : library_manager::enum_callback {
        bool found = false;
        bool on_item(const metadb_handle_ptr& h) override {
            found = std::strncmp(h->get_path(), "navidrome://", 12) == 0;
            return !found;
        }
    } finder;
    library_manager::get()->enum_items(finder);
    return finder.found;
}

inline navidrome::navidrome_library_api::ptr navidrome_library() {
    service_enum_t<navidrome::navidrome_library_api> e;
    navidrome::navidrome_library_api::ptr api;
    e.next(api);
    return api;
}

template <class T>
service_ptr_t<T> navidrome_library_as() {
    service_ptr_t<T> out;
    auto api = navidrome_library();
    if (api.is_valid() && api->is_configured()) api->service_query_t(out);
    return out;
}

}
