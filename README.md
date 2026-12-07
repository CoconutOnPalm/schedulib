# Schedulib
A flexible flow shop scheduling library - part of my engineering degree thesis

## Requirements

required:
 - `C++26` or higher
 - `cmake version ≥ 4.2`
 - `python 3.14+`

 Tested under `Ubuntu 26.04 LTS`

 dependencies:
  - [GoogleTest](https://github.com/google/googletest)
  - [toml++](https://github.com/marzer/tomlplusplus)
  - [threadpool](https://github.com/bshoshany/thread-pool)
  - [nlohmann's json](https://github.com/nlohmann/json)

all are automatically fetched via `FetchContent`.

## Building

```sh
git clone https://github.com/CoconutOnPalm/schedulib.git
cd schedulib

cmake -S . -B build
cmake --build ./build/ -j `nproc`
```

compilation produces two library files:
 - `lib/libschedulib.so` (release build)
 - `lib/libschedulib_dbg.so` (debug build)

Optionally, install it with
```sh
cmake --install build --prefix "$HOME/.local"
```

## CMake integration
The `schedulib` library can be integrated via CMake's `FetchContent`
```cmake
include(FetchContent)
FetchContent_Declare (
   schedulib
   GIT_REPOSITORY https://github.com/CoconutOnPalm/schedulib.git
)
FetchContent_MakeAvailable(schedulib)
```
```cmake
target_link_libraries(my-app PRIVATE schedulib)
```

## Testing

Tests consist of a (rather incomplete) set of unit tests and regression tests
```sh
ctest --test-dir ./build/ --output-on-failure
```

## Example
```cpp
#include <schedulib/schedulib.hpp>

int main() {
	// load from file or construct manually
	const auto solver = sl::load_from_file("test/samples/pinedo.yaml");
	if (!solver.has_value()) {
		std::println("Could not load the production environment");
		return 1;
	}

	if (!solver->validate()) {
		std::println("invalid environment");
		return 1;
	}

	// the environment can also be dumped to a file
	solver->dump("pinedo.yaml");

	// get the solution using a dispatching rule;
	sl::Schedule schedule = solver->bpss();
	
	// improve the solution
	schedule.tabu_search(sl::Neighborhood::N5, 1000, 10, 7);
	std::println("total weighted tardiness: {}", schedule.tardiness());
	std::println("makespan:                 {}", schedule.makespan());

	// dump the obtained schedule to a file
	schedule.dump_to_file("my-graph.yaml");
}
```
