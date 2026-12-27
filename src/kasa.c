#include <stdio.h>
#include "common.h"

int main(int argc, char *argv[]) {
    init_logger("KASA");
    save_log(LOG_INFO, "kasa");
    return 0;
}
