/**
 *  @author      Jeremy Simon Thornton
 *  @copyright   2026 Jeremy Simon Thornton
 */
#include <stdio.h>

#include "FXP/fxp_version.h"

int main() {
    printf("FXPLIB! v %s\n", fxp_version_string());
    return fxp_version() == FXP_VERSION ? 0 : 1;
}
