#pragma once

#include "shared.hpp"
#include "pbo/archive.hpp"

#include <string>


namespace acre { 
    namespace pbo {
        // Full path of an open file as UTF-8, in the extended form (starts with two backslashes and "?") that has no length limit. Empty if Windows cannot tell.
        std::string path_from_handle(void *file_);

        class search {
        public:
            search();
            search(const std::string &);

            const std::unordered_map<std::string, std::string> & file_index() { return _file_pbo_index; }
            // UTF-8 (acre::utf8ToWide before opening one)
            const std::vector<std::string> & active_pbo_list() { return _active_pbo_list;  }
        protected:
            bool index_files();
            bool index_files(const std::string &);
            bool generate_pbo_list();

            std::unordered_map<std::string, std::string> _file_pbo_index;

            std::vector<std::string> _active_pbo_list;
            std::vector<acre::pbo::archive_p> _archives;
        };
        typedef std::shared_ptr<search> search_p;
    }
}
