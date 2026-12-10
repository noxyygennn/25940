gcc -Wall -Wextra srv.c -o srv || exit 1
gcc -Wall -Wextra cl.c  -o cl  || exit 1

./srv &
SRV_PID=$!
trap 'kill $SRV_PID 2>/dev/null' EXIT
sleep 3

./cl & ./cl & ./cl & ./cl &

sleep 3
