cc -g "$@" -E \
-DTESTING \
-I$(pwd)/../portable/include \
-I$(pwd)/../src/coucal \
$(pwd)/../src/htspure.c


# teste maintenant que nos gardes fous de
# compilation fonctionnent
cc -g \
-DTESTING -DTHIS_SHOULD_NOT_COMPILE \
-I$(pwd)/../portable/include \
-I$(pwd)/../src/coucal \
$(pwd)/../src/htspure.c \
2>/dev/null

if [ $? -eq 0 ];then
 echo "failed to check that the program did in fact not compile">&2
 exit 1
fi
