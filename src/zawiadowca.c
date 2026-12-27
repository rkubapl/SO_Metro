#include <stdio.h>
#include "common.h"

int main(int argc, char *argv[]) {
    init_logger("ZAWIADOWCA");
    save_log(LOG_INFO, "zawiadowca");
    return 0;
}
