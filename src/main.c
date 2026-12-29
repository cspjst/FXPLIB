/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include <stdio.h>

#include "FXP/fxp_version.h"
#include "TEST/test_fxp.h"

int main() {
    printf("FXPLIB! v %s\n", fxp_version_string());
    if (fxp_version() != FXP_VERSION) return 1;
    return test_fxp();
}
