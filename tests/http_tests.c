#include "cons.h"
#include "http.h"
#include <assert.h>
#include <string.h>

int main(void) {
    char request[] = "GET /hello.css HTTP/1.1\r\nHost: localhost:9999\r\n";

    assert(check_get(request) == 3);
    assert(check_put(request) == -1);

    char uri[50];

    assert(get_uri(
        request + 4,
        sizeof(request) - 5,
        uri,
        sizeof(uri)
    ) == TRUE);

    assert(strcmp(uri, "/hello.css") == 0);

    return 0;
}