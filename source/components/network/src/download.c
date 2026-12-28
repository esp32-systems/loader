// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      download.c
//      Purpose :   A file from the internet to the SD card
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It goes in a file of another name until all of it has come, so what was there before isn't lost if it fails.
//

#include <string.h>
#include "esp_http_client.h"
#include "network_module_local.h"
#include "storage_module.h"

#define BLOCK           (0x8000)
#define PART            ".part"
#define READY_MS        (10000)                                                     // For the cable and an address

static const char *problem = "";
const char *NETProblem(void) { return problem; }

static bool _Fail(const char *why) { problem = why;return false; }

static bool _IsReady(void) {
    NETInitialise();
    for (const uint32_t from = COMClock();NETGetState() != NET_READY && COMClock() - from < READY_MS;) COMWait(20);
    switch (NETGetState()) {
        case NET_READY : return true;
        case NET_NOCABLE : return _Fail("There is no network cable");
        case NET_NOADDRESS : return _Fail("The network gives no address");
        default : return _Fail("The network doesn't work");
    }
}

//
//      GitHub's address for the latest release goes to one that ends /tag/ and its version.
//
bool NETLatest(const char *url,char *version,int size) {
    char address[256];
    version[0] = '\0';
    if (!_IsReady()) return false;
    if (!NETHttpLocation(url,address,sizeof(address))) return _Fail("GitHub doesn't answer");
    const char *tag = strstr(address,"/tag/");
    if (tag != NULL) snprintf(version,size,"%s",tag + 5);
    LOG("%s : %s",url,version);
    return true;
}

bool NETDownload(const char *url,char *name,void (*progress)(int percent)) {
    char part[FS_MAXFILENAMESIZE+1];
    if (!_IsReady()) return false;
    int error;
    void *from = NETHttpOpen(url,&error);
    if (from == NULL) return _Fail(error == NETERR_NOTFOUND ? "It isn't on GitHub" : "GitHub doesn't answer");
    const int64_t size = esp_http_client_get_content_length(from);
    snprintf(part,sizeof(part),"%.*s" PART,(int)(FS_MAXFILENAMESIZE - sizeof(PART)),name);
    uint8_t *block = malloc(BLOCK);
    const int32_t h = (block != NULL) ? FSOpenMode(part,FSMODE_WRITE | FSMODE_CREATE) : -1;
    int64_t got = 0;
    int n = 0;
    bool ok = (h >= 0) || _Fail("The SD card can't be written");
    while (ok && (n = NETHttpRead(from,block,BLOCK)) > 0) {
        if (FSWrite(h,block,n) != n) ok = _Fail("The SD card can't be written");
        got += n;
        if (size > 0 && progress != NULL) progress((int)(got * 100 / size));
    }
    if (ok && (n < 0 || size <= 0 || got != size)) ok = _Fail("It didn't all come");
    if (h >= 0 && FSClose(h) < 0 && ok) ok = _Fail("The SD card can't be written");
    NETHttpClose(from);free(block);
    if (ok) { FSDelete(name);if (FSRename(part,name) < 0) ok = _Fail("The SD card can't be written"); }
    if (!ok && h >= 0) FSDelete(part);
    LOG("%s : %d of %d bytes, %s",url,(int)got,(int)size,ok ? "done" : problem);
    return ok;
}
