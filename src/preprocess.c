#include "./preprocess.h"
#include "../tp/vbpp/common.h"
#include "../tp/vbpp/yacc_stuff.h"
#include "../tp/vbpp/vpp_yacc.h"
#include "../tp/vbpp/vpp_lex.h"

void
preProcessString(const char *s)
{
    yyscan_t scanner;
    VPPlex_init(scanner);
    YY_BUFFER_STATE buffer = VPP_scan_string(s, scanner);
    VPPparse();
    VPP_delete_buffer(buffer, scanner);
}
