#include "treewalk.h"

#include <iostream>

int main(int argc, char* argv[], char* envp[]) {
	std::shared_ptr<treewalk::directory_tree> tree{ treewalk::directory_tree::create() };
	tree->walk(L"F:/data/");

	auto directory_exclude_filter = treewalk::directory_filter::is_relative_to(L"treewalk");

	auto file_exclude_filter = filter::make_filter<treewalk::file_context>(
		[directory_exclude_filter](const treewalk::file_context& fc) {
			return !directory_exclude_filter->matches(*fc.tree);
		});

	auto directory_depth = treewalk::filter::max_depth(3);

	auto max_depth_results = tree->query_recursive(treewalk::filter::max_depth(3));

	auto min_depth_results = max_depth_results.query(treewalk::filter::min_depth(2));

	for (const auto& dir : min_depth_results.results) {
		std::wcout << dir->context->relative_path.generic_wstring() << "\n";
	}
}