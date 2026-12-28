cmake_minimum_required(VERSION 3.16)

project(glaurino_lizardino LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported)
if(ipo_supported)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE TRUE)
endif()

add_executable(
    glaurino_lizardino
    src/main.cpp
    src/benchmark.h
    src/benchmark.cpp
    src/bitbase.h
    src/bitbase.cpp
    src/bitboard.h
    src/color.h
    src/depth.h
    src/direction.h
    src/endgame.h
    src/endgame.cpp
    src/evaluate.h
    src/evaluate.cpp
    src/main.cpp
    src/misc.h
    src/misc.cpp
    src/movepick.h
    src/movepick.cpp
    src/piece.h
    src/piece.cpp
    src/san.h
    src/san.cpp
    src/scale.h
    src/search.h
    src/search.cpp
    src/square.h
    src/square.cpp
    src/thread.h
    src/uci.h
    src/uci.cpp
    src/ucioption.h
    src/ucioption.cpp
    src/value.h
    src/value.cpp
    src/glaurino_lizardino/book/ibook.h
    src/glaurino_lizardino/book/bookfactory.h
    src/glaurino_lizardino/book/bookfactory.cpp
    src/glaurino_lizardino/book/impl/polyglotbase.hpp
    src/glaurino_lizardino/book/impl/bookpolyglot.hpp
    src/glaurino_lizardino/book/impl/bookpolyglotinmemory.hpp
    src/glaurino_lizardino/evaluator/ievaluator.h
    src/glaurino_lizardino/evaluator/evaluatorfactory.h
    src/glaurino_lizardino/evaluator/evaluatorfactory.cpp
    src/glaurino_lizardino/evaluator/impl/evaluatorquickendgamepst.hpp
    src/glaurino_lizardino/evaluator/impl/evaluatorquickmiddlegamepst.hpp
    src/glaurino_lizardino/evaluator/impl/evaluatorquicknonpawnmaterial.h
    src/glaurino_lizardino/gamephase/igamephase.h
    src/glaurino_lizardino/gamephase/gamephasefactory.h
    src/glaurino_lizardino/gamephase/gamephasefactory.cpp
    src/glaurino_lizardino/gamephase/impl/gamephase.hpp
    src/glaurino_lizardino/genrand/igenrand.h
    src/glaurino_lizardino/genrand/genrandfactory.h
    src/glaurino_lizardino/genrand/genrandfactory.cpp
    src/glaurino_lizardino/genrand/impl/genrandstd.hpp
    src/glaurino_lizardino/genrand/impl/genrandpolyglotzobrist.hpp
    src/glaurino_lizardino/materialinfo/imaterialinfo.h
    src/glaurino_lizardino/materialinfo/materialinfofactory.h
    src/glaurino_lizardino/materialinfo/materialinfofactory.cpp
    src/glaurino_lizardino/materialinfo/impl/materialinfo.hpp
    src/glaurino_lizardino/materialinfotable/imaterialinfotable.h
    src/glaurino_lizardino/materialinfotable/materialinfotablefactory.h
    src/glaurino_lizardino/materialinfotable/materialinfotablefactory.cpp
    src/glaurino_lizardino/materialinfotable/impl/materialinfotable.hpp
    src/glaurino_lizardino/materialinfotable/impl/materialinfotablethreadsafe.hpp
    src/glaurino_lizardino/move/imove.h
    src/glaurino_lizardino/move/movefactory.h
    src/glaurino_lizardino/move/movefactory.cpp
    src/glaurino_lizardino/move/impl/move.hpp
    src/glaurino_lizardino/move/impl/movestructured.hpp
    src/glaurino_lizardino/movegen/imovegen.h
    src/glaurino_lizardino/movegen/movegenfactory.h
    src/glaurino_lizardino/movegen/movegenfactory.cpp
    src/glaurino_lizardino/movegen/impl/movegen.h
    src/glaurino_lizardino/movegen/impl/movegen.cpp
    src/glaurino_lizardino/pawninfo/ipawninfo.h
    src/glaurino_lizardino/pawninfo/pawninfofactory.h
    src/glaurino_lizardino/pawninfo/pawninfofactory.cpp
    src/glaurino_lizardino/pawninfo/impl/pawninfo.hpp
    src/glaurino_lizardino/pawninfotable/ipawninfotable.h
    src/glaurino_lizardino/pawninfotable/pawninfotablefactory.h
    src/glaurino_lizardino/pawninfotable/pawninfotablefactory.cpp
    src/glaurino_lizardino/pawninfotable/impl/pawninfotable.hpp
    src/glaurino_lizardino/pawninfotable/impl/pawninfotablethreadsafe.hpp
    src/glaurino_lizardino/popbit/ipopbit.h
    src/glaurino_lizardino/popbit/popbitfactory.h
    src/glaurino_lizardino/popbit/popbitfactory.cpp
    src/glaurino_lizardino/popbit/impl/popbitfoldedbitscan.hpp
    src/glaurino_lizardino/popbit/impl/popbitplainbitscan.hpp
    src/glaurino_lizardino/popbit/impl/popbitstd.hpp
    src/glaurino_lizardino/popcount/ipopcount.h
    src/glaurino_lizardino/popcount/popcountfactory.h
    src/glaurino_lizardino/popcount/popcountfactory.cpp
    src/glaurino_lizardino/popcount/impl/popcountloop.hpp
    src/glaurino_lizardino/popcount/impl/popcountstd.hpp
    src/glaurino_lizardino/popcount/impl/popcountswar32.hpp
    src/glaurino_lizardino/popcount/impl/popcountswar64.hpp
    src/glaurino_lizardino/position/iposition.h
    src/glaurino_lizardino/position/positionfactory.h
    src/glaurino_lizardino/position/positionfactory.cpp
    src/glaurino_lizardino/position/impl/position.h
    src/glaurino_lizardino/position/impl/position.cpp
    src/glaurino_lizardino/positionhash/ipositionhash.h
    src/glaurino_lizardino/positionhash/positionhashfactory.h
    src/glaurino_lizardino/positionhash/positionhashfactory.cpp
    src/glaurino_lizardino/positionhash/impl/positionhashzobrist.hpp
    src/glaurino_lizardino/positionhash/impl/positionhashpolyglotzobrist.hpp
    src/glaurino_lizardino/positionhistory/ipositionhistory.h
    src/glaurino_lizardino/positionhistory/positionhistoryfactory.h
    src/glaurino_lizardino/positionhistory/positionhistoryfactory.cpp
    src/glaurino_lizardino/positionhistory/impl/positionhistory.hpp
    src/glaurino_lizardino/searchmovestatistics/isearchmovestatistics.h
    src/glaurino_lizardino/searchmovestatistics/searchmovestatisticsfactory.h
    src/glaurino_lizardino/searchmovestatistics/searchmovestatisticsfactory.cpp
    src/glaurino_lizardino/searchmovestatistics/impl/searchmovestatistics.hpp
    src/glaurino_lizardino/searchmovestatistics/impl/searchmovestatisticsthreadsafe.hpp
    src/glaurino_lizardino/slidingattacksgen/islidingattacksgen.h
    src/glaurino_lizardino/slidingattacksgen/slidingattacksgenfactory.h
    src/glaurino_lizardino/slidingattacksgen/slidingattacksgenfactory.cpp
    src/glaurino_lizardino/slidingattacksgen/impl/slidingattacksgen.hpp
    src/glaurino_lizardino/slidingattacksgen/impl/slidingattacksgencompactrook.hpp
    src/glaurino_lizardino/slidingattacksgen/impl/slidingattacksgen32bit.hpp
    src/glaurino_lizardino/slidingattacksgen/impl/slidingattacksgensimple.hpp
    src/glaurino_lizardino/transpositiontable/itranspositiontable.h
    src/glaurino_lizardino/transpositiontable/transpositiontablefactory.h
    src/glaurino_lizardino/transpositiontable/transpositiontablefactory.cpp
    src/glaurino_lizardino/transpositiontable/impl/transpositiontableproxythreadsafe.hpp
    src/glaurino_lizardino/transpositiontable/impl/transpositiontable.hpp
    src/glaurino_lizardino/transpositiontable/impl/transpositiontablesafer.hpp
    src/glaurino_lizardino/transpositiontable/impl/transpositiontablemap.hpp
    src/glaurino_lizardino/transpositiontable/impl/transpositiontablenull.hpp
    src/glaurino_lizardino/transpositiontable/impl/ttentry/ittentry.h
    src/glaurino_lizardino/transpositiontable/impl/ttentry/ttentryfactory.h
    src/glaurino_lizardino/transpositiontable/impl/ttentry/ttentryfactory.cpp
    src/glaurino_lizardino/transpositiontable/impl/ttentry/impl/ttentry.hpp
    src/glaurino_lizardino/transpositiontable/impl/ttentry/impl/ttentrycsum.hpp
    src/uci/iuci.hpp)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    if(MINGW OR WIN32)
        target_link_options(glaurino_lizardino PRIVATE $<$<CONFIG:Release>:-static>)
    elseif(UNIX AND NOT APPLE)
        target_link_options(
            glaurino_lizardino PRIVATE $<$<CONFIG:Release>:-static-libgcc>
            $<$<CONFIG:Release>:-static-libstdc++>)
    endif()
endif()

if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(glaurino_lizardino PRIVATE
        -fconstexpr-ops-limit=134217728
    )
elseif (CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(glaurino_lizardino PRIVATE
        -fconstexpr-steps=134217728
    )
elseif (MSVC)
    target_compile_options(glaurino_lizardino PRIVATE
        /constexpr:steps134217728
    )
endif()

include(GNUInstallDirs)
install(
    TARGETS glaurino_lizardino
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
