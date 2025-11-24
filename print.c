#include <stdio.h>
#include "print.h"

#define OTYPE_VAR    0x0007
#define OTYPE_ARRAY  0x0008
#define OTYPE_RECORD 0x0009

#define ATYPE_Rpre   0x01
#define ATYPE_Rsafe  0x02
#define ATYPE_Rop    0x04
#define ATYPE_Wpre   0x08
#define ATYPE_Wsafe  0x10
#define ATYPE_Wop    0x20

char *dtype2string(uint16 dtype, uint16 bitlen) {
   static char str[32] = {0};

   switch (dtype) {
   case ECT_BOOLEAN:
      sprintf(str, "BOOLEAN");
      break;
   case ECT_INTEGER8:
      sprintf(str, "INTEGER8");
      break;
   case ECT_INTEGER16:
      sprintf(str, "INTEGER16");
      break;
   case ECT_INTEGER32:
      sprintf(str, "INTEGER32");
      break;
   case ECT_INTEGER24:
      sprintf(str, "INTEGER24");
      break;
   case ECT_INTEGER64:
      sprintf(str, "INTEGER64");
      break;
   case ECT_UNSIGNED8:
      sprintf(str, "UNSIGNED8");
      break;
   case ECT_UNSIGNED16:
      sprintf(str, "UNSIGNED16");
      break;
   case ECT_UNSIGNED32:
      sprintf(str, "UNSIGNED32");
      break;
   case ECT_UNSIGNED24:
      sprintf(str, "UNSIGNED24");
      break;
   case ECT_UNSIGNED64:
      sprintf(str, "UNSIGNED64");
      break;
   case ECT_REAL32:
      sprintf(str, "REAL32");
      break;
   case ECT_REAL64:
      sprintf(str, "REAL64");
      break;
   case ECT_BIT1:
      sprintf(str, "BIT1");
      break;
   case ECT_BIT2:
      sprintf(str, "BIT2");
      break;
   case ECT_BIT3:
      sprintf(str, "BIT3");
      break;
   case ECT_BIT4:
      sprintf(str, "BIT4");
      break;
   case ECT_BIT5:
      sprintf(str, "BIT5");
      break;
   case ECT_BIT6:
      sprintf(str, "BIT6");
      break;
   case ECT_BIT7:
      sprintf(str, "BIT7");
      break;
   case ECT_BIT8:
      sprintf(str, "BIT8");
      break;
   case ECT_VISIBLE_STRING:
      sprintf(str, "VISIBLE_STR(%d)", bitlen);
      break;
   case ECT_OCTET_STRING:
      sprintf(str, "OCTET_STR(%d)", bitlen);
      break;
   default:
      sprintf(str, "dt:0x%4.4X (%d)", dtype, bitlen);
   }
   return str;
}

char *access2string(uint16 access) {
   static char str[32] = {0};

   sprintf(str, "%s%s%s%s%s%s",
           ((access & ATYPE_Rpre) != 0 ? "R" : "_"),
           ((access & ATYPE_Wpre) != 0 ? "W" : "_"),
           ((access & ATYPE_Rsafe) != 0 ? "R" : "_"),
           ((access & ATYPE_Wsafe) != 0 ? "W" : "_"),
           ((access & ATYPE_Rop) != 0 ? "R" : "_"),
           ((access & ATYPE_Wop) != 0 ? "W" : "_"));
   return str;
}

char *otype2string(uint16 otype) {
   static char str[32] = {0};

   switch (otype) {
   case OTYPE_VAR:
      sprintf(str, "VAR");
      break;
   case OTYPE_ARRAY:
      sprintf(str, "ARRAY");
      break;
   case OTYPE_RECORD:
      sprintf(str, "RECORD");
      break;
   default:
      sprintf(str, "ot:0x%4.4X", otype);
   }
   return str;
}
