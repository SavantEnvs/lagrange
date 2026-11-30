/* Gemini / Spartan response header parsing (lib/core/src/gmrequest.c): every byte a server sends
   goes through processIncomingData_GmRequest_ (Gemini over TLS) or processSpartanData_GmRequest_
   (Spartan over a plain socket), which buffer the header line, split off the body, match the
   status code and sanitize <META> in place. Those are static, so the source file is included
   here; its public functions replace libcore.a's gmrequest.o at link time.

   Input: byte 0 selects the protocol (0 Gemini, 1 Spartan, 2 a Gemini relay proxy passing on a
   raw Spartan response: "20 application/x-lagrange-raw\r\n" then Spartan's own header), byte 1
   is the read size (how the socket hands data over in pieces; 0 = everything at once), the rest
   is the server's response stream. Reads stop once the request is finished, as in
   readIncoming_GmRequest_. */
#include "common.h"
#include "../../lib/core/src/gmrequest.c"

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    lagrangeFuzzInit_();
    static iTools *tools = NULL;
    if (!tools) {
        tools = new_Tools(); /* the app's global tool set: built-in filters only, read-only */
    }
    if (size < 2) return -1;
    const int    mode  = data[0] % 3;
    const size_t chunk = data[1] ? data[1] : (size_t) -1;
    data += 2;
    size -= 2;
    iBeginCollect();
    iGmRequest *d = new_GmRequest(NULL);
    d->state = receivingHeader_GmRequestState;
    if (mode == 2) {
        d->isRelayProxy = iTrue;
        d->rawProtocol  = spartan_GmRawProtocol;
    }
    size_t pos = 0;
    while (pos < size && d->state != finished_GmRequestState &&
           d->state != failure_GmRequestState) {
        const size_t n   = size - pos < chunk ? size - pos : chunk;
        iBlock      *blk = newData_Block(data + pos, n);
        lock_Mutex(d->mtx);
        if (mode == 1) {
            processSpartanData_GmRequest_(d, blk);
        }
        else {
            processIncomingData_GmRequest_(d, blk);
        }
        unlock_Mutex(d->mtx);
        delete_Block(blk);
        pos += n;
    }
    iRelease(d);
    iEndCollect();
    return 0;
}
