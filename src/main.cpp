/*
  Glaurung, a UCI chess playing engine.
  Copyright (C) 2004-2008 Tord Romstad

  Glaurung is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.
  
  Glaurung is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.
  
  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

////
//// Includes
////

#include "benchmark.h"
#include "bitboard.h"
#include "endgame.h"
#include "evaluate.h"
#include "glaurino_lizardino/evaluator/evaluatorfactory.h"
#include "misc.h"
#include "search.h"
#include "uci.h"
#include "ucioption.h"
#include <iostream>

////
//// Functions
////

int main(int argc, char *argv[])
{
    // Disable IO buffering
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    // Initialization

    using namespace Glaurung;

    init_bitboards();
    init_uci_options();
    evalQuickMg = EvaluatorFactory::Create(get_option_value_int("Randomness"),
                                           EvaluatorFactory::IMPL::G22_QUICK_MIDDLEGAME_PST);
    evalQuickEg = EvaluatorFactory::Create(get_option_value_int("Randomness"),
                                           EvaluatorFactory::IMPL::G22_QUICK_ENDGAME_PST);
    init_eval(1);
    init_bitbases();
    init_threads();

    // Process command line arguments
    if (argc >= 2) {
        if (std::string(argv[1]) == "bench") {
            if (argc != 4) {
                std::cout << "Usage: glaurung bench <hash> <threads>" << std::endl;
                std::exit(0);
            }
            benchmark(std::string(argv[2]), std::string(argv[3]));
            return 0;
        }
    }

    // Print copyright notice
    std::cout << engine_name() << std::endl;
    std::cout << "Copyright (C) 2004-2008 Tord Romstad" << std::endl;
    std::cout << "Copyright (C) 2026 SilnyiKrasivyiDiadenka" << std::endl;
    std::cout << "https://github.com/SilnyiKrasivyiDiadenka/glaurino_lizardino" << std::endl;

    // Enter UCI mode
    uci_main_loop();

    return 0;
}
