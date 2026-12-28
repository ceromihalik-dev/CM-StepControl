set -euo pipefail
cd "$(dirname "$0")"
g++ -Imock -std=c++17 -Wall -O2 run.cpp -o motion
./motion | tee motor.log
g++ -Imock -std=c++17 -O2 -DSHARE -shared -fPIC run.cpp -o motion.so

g++ -Imock -std=c++17 -Wall -O2 time_test.cpp -o time_test
./time_test | tee time_test.log
g++ -Imock -std=c++17 -Wall -O2 dimmer.cpp -o dimmer
./dimmer | tee dimmer.log

g++ -Imock -std=c++17 -Wall -O2 hardware.cpp -o hardware
./hardware | tee hardware.log

g++ -Imock -std=c++17 -Wall -O2 uln.cpp -o uln
./uln | tee uln.log

g++ -Imock -std=c++17 -Wall -O2 factory.cpp -o factory-test
./factory-test | tee factory.log

g++ -Imock -std=c++17 -Wall -O2 transmission.cpp -o transmission-test
./transmission-test | tee transmission.log

g++ -Imock -std=c++17 -Wall -O2 restart_guard.cpp -o restart-test
./restart-test | tee restart_guard.log

g++ -Imock -std=c++17 -Wall -O2 restart_matrix.cpp -o restart-matrix
./restart-matrix | tee restart_matrix.log

g++ -Imock -std=c++17 -Wall -O2 power.cpp -o power-test
./power-test | tee power.log
