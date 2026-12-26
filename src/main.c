#include <stdio.h>
#include "common.h"

int main(int argc, char *argv[]) {
    init_logger(argv[0]);
    save_log(LOG_INFO, "witaj swiecie!");
    return 0;
}
