#include "./preprocess.h"
#include "../tp/vbpp/common.h"
#include "../tp/vbpp/yacc_stuff.h"
#include "../tp/vbpp/vpp_yacc.h"
#include "../tp/vbpp/vpp_lex.h"
GOutputStream *g_stream_copy;

int
preProcessString(const char *s, GOutputStream *g_stream, errHandle *err)
{
    g_stream_copy = g_stream;
    vppscan_t scanner;
    //VPPlex_init(scanner);
    YY_BUFFER_STATE buffer = VPP_scan_string(s);
    VPPparse(scanner, err, g_stream);
    VPP_delete_buffer(buffer);

    return 0;
}
