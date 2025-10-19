#ifndef MODULES_HELPERS_H_
#define MODULES_HELPERS_H_

#include <omnetpp.h>
#include <map>
#include <sstream>
using namespace omnetpp;
using namespace std;

/*
Message kinds:
  10 = DNS_QUERY
  11 = DNS_RESPONSE
  20 = HTTP_GET
  21 = HTTP_RESPONSE

  30 = RDT_DATA
  31 = RDT_ACK

For all messages we set:
  par("src") : long  logical sender address
  par("dst") : long  logical destination address

Plus (existing):
  DNS_QUERY:    par("qname"): string
  DNS_RESPONSE: par("qname"): string, par("answer"): long (HTTP addr)
  HTTP_GET:     par("path"): string (optional)
  HTTP_RESPONSE:par("bytes"): long (payload size)

New (RDT):
  RDT_DATA: par("seq"): long  (0 or 1), par("payloadBytes"): long
  RDT_ACK:  par("seq"): long  (acknowledges last correctly received DATA with this seq)
*/

enum {
    DNS_QUERY=10, DNS_RESPONSE=11,
    HTTP_GET=20, HTTP_RESPONSE=21,
    RDT_DATA=30, RDT_ACK=31
};

static cMessage* mk(const char* name, int kind, long src, long dst) {
    auto *m = new cMessage(name, kind);
    m->addPar("src").setLongValue(src);
    m->addPar("dst").setLongValue(dst);
    return m;
}
static inline long SRC(cMessage* m){ return m->par("src").longValue(); }
static inline long DST(cMessage* m){ return m->par("dst").longValue(); }

#endif /* MODULES_HELPERS_H_ */
