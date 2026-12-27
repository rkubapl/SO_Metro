#include <stdio.h>
#include "common.h"

int main(int argc, char *argv[]) {
    init_logger("PASAZER");
    save_log(LOG_INFO, "pasazer");
    return 0;
}
