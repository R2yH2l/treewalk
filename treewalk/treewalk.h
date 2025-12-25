#pragma once

#ifndef _TREEWALK_H_
#define _TREEWALK_H_

#include "filter.h"

#include <filesystem>
#include <string>
#include <set>
#include <cstdint>
#include <memory>
#include <utility>
#include <algorithm>
#include <vector>
#include <stack>
#include <deque>

namespace treewalk {

    struct directory_tree;
    template<typename T>
    struct query_result;

    /* file context containing all relevant attributes */
    struct file_context {
        std::wstring filename;
        std::wstring extension;
        std::filesystem::file_type type;
        uint64_t depth;
        std::filesystem::path absolute_path;
        std::filesystem::path relative_path;
        std::shared_ptr<directory_tree> tree;

        file_context(
            const std::wstring& filename,
            const std::wstring& extension,
            std::filesystem::file_type type,
            uint64_t depth,
            const std::filesystem::path& absolute_path,
            const std::filesystem::path& relative_path,
            std::shared_ptr<directory_tree> tree)
            : filename(filename)
            , extension(extension)
            , type(type)
            , depth(depth)
            , absolute_path(absolute_path)
            , relative_path(relative_path)
            , tree(std::move(tree))
        {}
    };

    struct compare_file_context {
        bool operator()(const std::shared_ptr<file_context> lhs, const std::shared_ptr<file_context> rhs) const {
            return lhs->filename < rhs->filename;
        }
    };

    struct directory_tree : public std::enable_shared_from_this<directory_tree> {
        std::shared_ptr<file_context> context{};
        std::set<std::shared_ptr<directory_tree>> directories{};
        std::set<std::shared_ptr<file_context>, compare_file_context> files{};

        /* create a shared_ptr to a new directory_tree */
        static std::shared_ptr<directory_tree> create() { return std::make_shared<directory_tree>(); }

        void walk(const std::filesystem::path& root);

        query_result<file_context> query(const ::filter::filter_ptr<file_context>& filter) const;
        query_result<directory_tree> query(const ::filter::filter_ptr<directory_tree>& filter) const;
        query_result<file_context> query_recursive(const ::filter::filter_ptr<file_context>& filter) const;
        query_result<directory_tree> query_recursive(const ::filter::filter_ptr<directory_tree>& filter) const;
    };

    template<typename T>
    struct query_result {
        std::set<std::shared_ptr<T>> results{};

        query_result query(const ::filter::filter_ptr<file_context>& filter) const;
        query_result query(const ::filter::filter_ptr<directory_tree>& filter) const;
    };

    /* generic filters */
    namespace filter {

        inline auto min_depth(const uint64_t& min_depth) {
            return ::filter::make_filter<directory_tree>(
                [min_depth](const directory_tree& dt) {
                    return dt.context->depth >= min_depth;
                });
        }

        inline auto max_depth(const uint64_t& max_depth) {
            return ::filter::make_filter<directory_tree>(
                [max_depth](const directory_tree& dt) {
                    return dt.context->depth <= max_depth;
                });
        }

    }

    /* file context specific filters */
    namespace file_filter {

        inline auto extension(const std::wstring& ext) {
            return ::filter::make_filter<file_context>(
                [ext](const file_context& fc) {
                    return fc.extension == ext;
                });
        }

        inline auto is_relative_to(const std::wstring& pattern) {
            return ::filter::make_filter<file_context>(
                [pattern](const file_context& fc) {
                    return fc.filename.find(pattern) != std::wstring::npos;
                });
        }

        inline auto max_depth(uint64_t max_depth) {
            return ::filter::make_filter<file_context>(
                [max_depth](const file_context& fc) {
                    return fc.depth < max_depth;
                });
        }

        inline auto is_directory() {
            return ::filter::make_filter<file_context>(
                [](const file_context& fc) {
                    return fc.type == std::filesystem::file_type::directory;
                });
        }

        inline auto is_regular_file() {
            return ::filter::make_filter<file_context>(
                [](const file_context& fc) {
                    return fc.type == std::filesystem::file_type::regular;
                });
        }

    }

    /* directory tree specific filters */
    namespace directory_filter {

        inline auto is_empty() {
            return ::filter::make_filter<directory_tree>(
                [](const directory_tree& dt) {
                    return dt.files.empty() && dt.directories.empty();
                });
        }

        inline auto contains_subdirectories() {
            return ::filter::make_filter<directory_tree>(
                [](const directory_tree& dt) {
                    return !dt.directories.empty();
                });
        }

        inline auto contains_files() {
            return ::filter::make_filter<directory_tree>(
                [](const directory_tree& dt) {
                    return !dt.files.empty();
                });
        }

        inline auto min_file_count(uint64_t min_files = 1) {
            return ::filter::make_filter<directory_tree>(
                [min_files](const directory_tree& dt) {
                    return dt.files.size() >= min_files;
                });
        }

        inline auto min_directory_count(uint64_t min_directories = 1) {
            return ::filter::make_filter<directory_tree>(
                [min_directories](const directory_tree& dt) {
                    return dt.directories.size() >= min_directories;
                });
        }

        inline auto is_relative_to(const std::wstring& pattern) {
            return ::filter::make_filter<directory_tree>(
                [pattern](const directory_tree& dt) {
                    std::filesystem::path p{ dt.context->relative_path };
                    if (dt.context->type == std::filesystem::file_type::regular)
                        p = p.parent_path();

                    std::vector<std::wstring> seq{};
                    for (const auto& part : p) {
                        if (part == pattern)
                            return true;

                        seq.push_back(part);
                    }

                    /* forward passing check */
                    std::wstring eval_path{};
                    for (size_t ind{}; ind < seq.size(); ind++) {
                        eval_path.append(seq[ind]);

                        if (eval_path == pattern)
                            return true;

                        if (ind != seq.size() - 1)
                            eval_path.append(L"/");
                    }
                    if (eval_path == pattern)
                        return true;

                    /* backward passing check */
                    eval_path.clear();

                    for (size_t ind{ seq.size() - 1 }; ind < seq.size() && ind >= 0; ind--) {
                        eval_path.append(seq[ind]);

                        if (eval_path == pattern)
                            return true;

                        if (ind != 0)
                            eval_path.append(L"/");
                    }
                    if (eval_path == pattern)
                        return true;

                    return false;
                });
        }

        inline auto contains_files_matching(const ::filter::filter_ptr<file_context>& file_filter) {
            return ::filter::make_filter<directory_tree>(
                [file_filter](const directory_tree& dt) {
                    return std::any_of(dt.files.begin(), dt.files.end(),
                        [&](const auto& file) { return file_filter->matches(*file); });
                });
        }

        inline auto only_contains_files_matching(const ::filter::filter_ptr<file_context>& file_filter) {
            return ::filter::make_filter<directory_tree>(
                [file_filter](const directory_tree& dt) {
                    return std::all_of(dt.files.begin(), dt.files.end(),
                        [&](const auto& file) { return file_filter->matches(*file); });
                });
        }

        inline auto has_file_matching(const ::filter::filter_ptr<file_context>& file_filter) {
            return ::filter::make_filter<directory_tree>(
                [file_filter](const directory_tree& dt) {
                    return !dt.query(file_filter).results.empty();
                });
        }

        inline auto has_directory_matching(const ::filter::filter_ptr<directory_tree>& directory_filter) {
            return ::filter::make_filter<directory_tree>(
                [directory_filter](const directory_tree& dt) {
                    return !dt.query(directory_filter).results.empty();
                });
        }

    }

}

#endif // !_TREEWALK_H_