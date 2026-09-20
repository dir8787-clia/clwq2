#pragma once
#include <freerdp/freerdp.h>
#include <freerdp/gdi/gdi.h>

class RdpClient;

struct RdpContext {
    rdpContext _context;
    RdpClient* clientWrapper;
    rdpGdi* gdi;
};

#define GET_CUSTOM_CONTEXT(_instance) ((RdpContext*)(_instance)->context)
