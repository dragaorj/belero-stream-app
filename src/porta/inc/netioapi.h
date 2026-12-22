// rede.cpp: /proc/net/dev; getifaddrs no Mac
#pragma once
#include "winsock2.h"
enum IF_OPER_STATUS { IfOperStatusUp = 1, IfOperStatusDown };
struct MIB_IF_ROW2 { struct { bool HardwareInterface, FilterInterface; } InterfaceAndOperStatusFlags; IF_OPER_STATUS OperStatus; ULONG64 InOctets, OutOctets; };
struct MIB_IF_TABLE2 { ULONG NumEntries; MIB_IF_ROW2 Table[1]; }; // a tabela segue depois do fim
DWORD GetIfTable2(MIB_IF_TABLE2 **t); // 0 é certo
void FreeMibTable(void *t);
