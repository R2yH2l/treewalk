#include "treewalk.h"

namespace treewalk {

    void directory_tree::walk(const std::filesystem::path& root) {
        /* root must be a directory */
        if (!std::filesystem::is_directory(root)) return;

        context.reset();
        directories.clear();
        files.clear();

        /* this is the record of the root directory itself */
        context = std::make_shared<file_context>(
            /* filename */
            root.filename().generic_wstring(),
            /* extension */
            L"",
            /* type */
            std::filesystem::file_type::directory,
            /* depth */
            0,
            /* absolute path */
            root.generic_wstring(),
            /* relative path */
            L"/",
            /* pointer to this directory_tree */
            shared_from_this()
        );

        /* stack holds the file_context of discovered diectories */
        std::stack<std::shared_ptr<file_context>> directory_stack{};
        directory_stack.push(context);

        /* loop over directories */
        while (!directory_stack.empty()) {
            std::shared_ptr<file_context> current_directory{ directory_stack.top() };
            directory_stack.pop();

            for (auto& entry : std::filesystem::directory_iterator(current_directory->absolute_path)) {
                if (std::filesystem::is_directory(entry)) {
                    /* make a new tree for each directory */
                    std::shared_ptr<directory_tree> new_tree{ directory_tree::create() };
                    std::shared_ptr<file_context> new_context{ std::make_shared<file_context>(
                        /* filename */
                        entry.path().filename().generic_wstring(),
                        /* extension */
                        L"",
                        /* type */
                        std::filesystem::file_type::directory,
                        /* depth */
                        current_directory->depth + 1,
                        /* absolute path */
                        entry.path().generic_wstring(),
                        /* relative path */
                        std::filesystem::relative(entry.path(), root).generic_wstring(),
                        /* a pointer to a new tree */
                        new_tree
                    ) };
                    new_tree->context = new_context;

                    /* add the new directory_tree to the parent's directories set */
                    current_directory->tree->directories.insert(new_tree);
                    directory_stack.push(new_context); /* push the new directory context onto the stack */
                }
                else if (std::filesystem::is_regular_file(entry)) {
                    /* create the context for the file */
                    std::shared_ptr<file_context> new_context{ std::make_shared<file_context>(
                        /* filename */
                        entry.path().filename().generic_wstring(),
                        /* extension */
                        entry.path().extension().generic_wstring(),
                        /* type */
                        std::filesystem::file_type::regular,
                        /* depth */
                        current_directory->depth + 1,
                        /* absolute path */
                        entry.path().generic_wstring(),
                        /* relative path */
                        std::filesystem::relative(entry.path(), root).generic_wstring(),
                        /* regular files are owned by a directory_tree */
                        current_directory->tree
                    ) };

                    /* regular files are placed into the parent's files set */
                    current_directory->tree->files.insert(new_context);
                }
            }
        }
    }

    query_result<file_context> directory_tree::query(const ::filter::filter_ptr<file_context>& filter) const {
        query_result<file_context> qr{};
        for (const auto& file : files) { if (filter->matches(*file)) { qr.results.insert(file); } }
        return qr;
    }
    query_result<directory_tree> directory_tree::query(const ::filter::filter_ptr<directory_tree>& filter) const {
        query_result<directory_tree> qr{};
        for (const auto& directory : directories) { if (filter->matches(*directory)) { qr.results.insert(directory); } }
        return qr;
    }
    query_result<file_context> directory_tree::query_recursive(const ::filter::filter_ptr<file_context>& filter) const {
        query_result<file_context> qr{};
        std::deque<std::shared_ptr<directory_tree>> queue{ context->tree };

        while (!queue.empty()) {
            auto current = queue.front();
            queue.pop_front();

            /* add files from current directory */
            for (const auto& file : current->files) {
                if (filter->matches(*file)) {
                    qr.results.insert(file);
                }
            }

            /* add subdirectories to queue */
            for (const auto& dir : current->directories) {
                queue.push_back(dir);
            }
        }
        return qr;
    }
    query_result<directory_tree> directory_tree::query_recursive(const ::filter::filter_ptr<directory_tree>& filter) const {
        query_result<directory_tree> qr{};
        std::deque<std::shared_ptr<directory_tree>> queue{ context->tree };

        while (!queue.empty()) {
            auto current = queue.front();
            queue.pop_front();

            /* process subdirectories and add to queue */
            for (const auto& dir : current->directories) {
                if (filter->matches(*dir)) {
                    qr.results.insert(dir);
                }
                queue.push_back(dir);
            }
        }
        return qr;
    }

    query_result<file_context> query_result<file_context>::query(const ::filter::filter_ptr<file_context>& filter) const {
        query_result<file_context> qr{};
        for (const auto& entry : results) {
            if (filter->matches(*entry)) {
                qr.results.insert(entry);
            }
        }
        return qr;
    }
    query_result<directory_tree> query_result<directory_tree>::query(const ::filter::filter_ptr<directory_tree>& filter) const {
        query_result<directory_tree> qr{};
        for (const auto& entry : results) {
            if (filter->matches(*entry)) {
                qr.results.insert(entry);
            }
        }
        return qr;
    }

}