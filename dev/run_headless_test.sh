#!/bin/sh
# Testes sem janela/GPU: usam stubs mínimos do raylib (dev/stub) mas leem os assets de verdade.
# Rode da raiz do projeto: sh dev/run_headless_test.sh
set -e
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_player.cpp dev/stub/raystub.cpp src/map_sf.cpp src/character.cpp src/player.cpp -o /tmp/drillz_test_player
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_cars.cpp dev/stub/raystub.cpp src/map_sf.cpp src/vehicle.cpp -o /tmp/drillz_test_cars
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_weapons.cpp dev/stub/raystub.cpp src/map_sf.cpp src/vehicle.cpp src/weapons.cpp src/character.cpp src/player.cpp -o /tmp/drillz_test_weapons
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_zombies.cpp dev/stub/raystub.cpp src/map_sf.cpp src/vehicle.cpp src/zombies.cpp src/peoplenav.cpp -o /tmp/drillz_test_zombies
echo "=== player ==="; /tmp/drillz_test_player
echo "=== carros ==="; /tmp/drillz_test_cars
echo "=== armas ==="; /tmp/drillz_test_weapons
echo "=== zumbis ==="; /tmp/drillz_test_zombies
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_enemies.cpp dev/stub/raystub.cpp src/map_sf.cpp src/vehicle.cpp src/zombies.cpp src/peoplenav.cpp src/enemies.cpp src/world.cpp src/save.cpp src/character.cpp src/weapons.cpp -o /tmp/drillz_test_enemies
echo "=== soldados, viaturas, airdrop, save ==="; /tmp/drillz_test_enemies
g++ -std=c++17 -O1 -Idev/stub -Isrc dev/test_mp.cpp dev/stub/raystub.cpp src/map_sf.cpp src/vehicle.cpp src/zombies.cpp src/peoplenav.cpp src/character.cpp src/net.cpp src/mp.cpp -o /tmp/drillz_test_mp
echo "=== co-op (host + cliente em 127.0.0.1) ==="; /tmp/drillz_test_mp
