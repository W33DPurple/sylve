#pragma once
// Read before every C++ file on Linux and macOS (app/Makefile: -include). The code is written against MinGW's library,
// whose headers bring one another; those of the other systems do not in the same places.
// The system's P_ALL (waitid(), read by <stdlib.h> on macOS): ORAGE, FORET, RACINE and SPORE have theirs.
#define P_ALL sys_P_ALL
#include <sys/wait.h>
#include <stdlib.h>
#undef P_ALL
// W_OK of access(): the reader of the wavetables has its own. R_OK stays: <fcntl.h> looks at it before it writes them again.
#include <unistd.h>
#include <fcntl.h>
#undef W_OK
#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <climits>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <deque>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <numeric>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
// Names <math.h> takes as macros on some systems, that are words here.
#undef DOMAIN
#undef SING
#undef OVERFLOW
#undef UNDERFLOW
#undef TLOSS
#undef PLOSS
#undef HUGE
