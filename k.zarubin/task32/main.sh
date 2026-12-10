#!/bin/bash
cd "`dirname "$0"`" || exit 1

gcc -Wall -Wextra srv.c -o srv -lsocket -lnsl || exit 1
gcc -Wall -Wextra cl.c  -o cl  -lsocket -lnsl || exit 1

./srv &
SRV_PID=$!
trap 'kill $SRV_PID 2>/dev/null' EXIT
sleep 1

CL_PIDS=""
for i in 1 2 3 4; do
    ./cl &
    CL_PIDS="$CL_PIDS $!"
done

wait $CL_PIDS
sleep 1
