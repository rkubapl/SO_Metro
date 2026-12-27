#include <stdio.h>
#include "common.h"

int main(int argc, char *argv[]) {
    init_logger("MASZYNISTA");
    save_log(LOG_INFO, "maszynista");
    return 0;
}
