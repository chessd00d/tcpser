// SPDX-License-Identifier: GPL-2.0-or-later
// Exercise the emulator over IP232. Only the smoke mode is for a local build.
#include <arpa/inet.h>
#include <inttypes.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static int line, carrier, iac;
static char reply[4096];
#define check(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s, reply [%s]\n",__LINE__, #x, reply); exit(1); } } while(0)
static void sendall(int fd, const void *data, size_t size) {
  const char *p=data;
  while (size) {
    ssize_t n=write(fd,p,size);
    check(n>0);
    p+=n; size-=n;
  }
}
static void encode(const unsigned char *p, int n) {
  unsigned char bytes[4096];
  int j=0;
  for(int i=0;i<n;i++) {
    bytes[j++]=p[i];
    if(p[i]==255) bytes[j++]=255;
  }
  sendall(line,bytes,j);
}
static int decode(unsigned char *p, int n) {
  int j=0;
  for(int i=0;i<n;i++) {
    if (iac) {
      iac=0;
      if (p[i]!=255) {carrier=p[i]&1; continue;}
    } else if (p[i]==255) {iac=1; continue;}
    p[j++]=p[i];
  }
  return j;
}
static int collect(int wait) {
  struct pollfd p={line,POLLIN,0};
  int used=0;
  while (poll(&p,1,wait)>0) {
    unsigned char *buf=(unsigned char *)reply+used;
    int n=read(line,buf,sizeof(reply)-1-used);
    check(n>0);
    used+=decode(buf,n);
    if (used) wait=100;
  }
  reply[used]=0;
  return used;
}
static void dtr(int value) {
  unsigned char change[2]={255,value};
  sendall(line,change,2);
  usleep(250000);
}
static void cmd(const char *at, const char *result) {
  char str[1200];
  snprintf(str,sizeof(str),"%s\r",at);
  sendall(line,str,strlen(str));
  collect(*result ? 1500 : 250);
  fprintf(stderr,"%s => %s\n",at,reply);
  check(!strcmp(reply,result));
}
#define OK "\r\nOK\r\n"
#define ERROR "\r\nERROR\r\n"
#define CONNECT "\r\nCONNECT 57600\r\n"
#define WIN "AT&FE0V1&C1&D2S95=47S0=0"
#define LOW "ATS7=60L0M1&K3N1X3"
#define EXT "\r\n+MCR: NONE\r\n\r\n+MRR: 57600\r\n\r\n+ER: NONE\r\n\r\n+DR: NONE\r\n" CONNECT
#define DIAL "ATDT01865123123"
/* Compare the entire status reply, including its final Q/V result. Only
 * the two byte counts may vary. No number, address or payload may leak. */
static void status(const char *request, const char *model, int dcd, int connected, const char *result) {
  static uint64_t prev_rx, prev_tx;
  static int prev_size;
  char expected[512];
  uint64_t rx, tx;
  sendall(line,request,strlen(request));
  int n=collect(1500);
  fprintf(stderr,"%s => %s\n",request,reply);
  const char *counts=strstr(reply,"RX_BYTES=");
  check(counts && sscanf(counts,"RX_BYTES=%" SCNu64 " TX_BYTES=%" SCNu64,&rx,&tx)==2);
  check(rx>prev_rx && tx>prev_tx);
  /* A/ follows the previous report immediately with echo off. */
  if(!strcmp(request,"A/"))
    check(rx==prev_rx+2 && tx==prev_tx+prev_size);
  prev_rx=rx; prev_tx=tx;
  prev_size=n;
  int size=snprintf(expected,sizeof(expected),
    "\r\nSTATUS\r\n%s\r\nKiloBaud Internet Systems"
    "\r\nPORT=IP232 OWNER=VIRTUAL"
    "\r\nDTE=57600 DCE=57600 IN=NA OUT=NA"
    "\r\nFLOW=&K3 RTSCTS=NA IXON=NA IXOFF=NA"
    "\r\nDCD=%d DTR=1 CTS=NA MODE=COMMAND CONNECTED=%d"
    "\r\nRX_BYTES=%" PRIu64 " TX_BYTES=%" PRIu64 "%s",model,dcd,connected,rx,tx,result);
  check(n==size && !strcmp(reply,expected) && carrier==dcd);
}

static void online(void) {
  cmd(DIAL, CONNECT);
  check(carrier);
}
static void echo_bytes(const unsigned char *s,int n) {
  encode(s,n);
  check(collect(1800)==n && !memcmp(reply,s,n));
}
static void relay(void) {
  struct pollfd fds[]={{0,POLLIN,0},{line,POLLIN,0}};
  unsigned char buf[1024];
  while(poll(fds,2,60000)>0) {
    for (int i=0;i<2;i++) if(fds[i].revents) {
      int n=read(fds[i].fd,buf,sizeof(buf));
      if(n<=0) return;
      if(i) sendall(1,buf,decode(buf,n));
      else encode(buf,n);
    }
  }
}
int main(int argc,char **argv) {
  check(argc==2);
  line=socket(AF_INET,SOCK_STREAM,0);
  struct sockaddr_in addr={.sin_family=AF_INET,.sin_port=htons(25232),.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
  check(connect(line,(void *)&addr,sizeof(addr))==0);
  dtr(1);
  if(!strcmp(argv[1],"restore")) {
    cmd("ATS95?","\r\n047" OK);
    cmd("ATI","\r\nEdited KB-56" OK);
    cmd("AT+GMM","\r\nEdited KB-56" OK);
    cmd("AT+GCI?","\r\n+GCI: AF" OK);
    status("AT$STATUS\r","Edited KB-56",0,0,OK);
    cmd("ATZ0",OK);
    cmd("ATS95?","\r\n003" OK);
    cmd("AT&FE0",OK);
    cmd("ATS95?","\r\n000" OK);
    puts("RESTART AND IDENTITY PASS");
    return 0;
  }
  cmd("ATE0","ATE0\r" OK);
  if(!strcmp(argv[1],"smoke")) {
    cmd("AT",OK);
    cmd(WIN,OK);
    cmd(LOW,OK);
    cmd("ATS95?","\r\n047" OK);
    cmd("AT+GCI?","\r\n+GCI: B4" OK);
    cmd("AT+IPR?","\r\n+IPR: 57600" OK);
    cmd("AT+IFC?","\r\n+IFC: 2,2" OK);
    cmd("ATL4",ERROR);
    cmd("AT",OK);
    puts("LOCAL SMOKE PASS");
    return 0;
  }
  if(!strcmp(argv[1],"disabled")) {
    cmd("AT$STATUS",ERROR);
    cmd("at$status",ERROR);
    cmd("AT",OK);
    puts("STATUS DISABLED PASS");
    return 0;
  }
  if(!strcmp(argv[1],"ppp")) {
    cmd(WIN,OK);
    cmd(LOW,OK);
    cmd(DIAL,EXT);
    relay();
    return 0;
  }
  if(!strcmp(argv[1],"corrupt")) {
    cmd("ATS95?","\r\n000" OK);
    puts("DAMAGED PROFILE FALLBACK PASS");
    return 0;
  }
  cmd("ATI","\r\nKiloBaud KB-56" OK);
  cmd("ATI4","\r\nKiloBaud Internet Systems" OK);
  cmd("AT+GMI","\r\nKiloBaud Internet Systems" OK);
  cmd("at+gmm?","\r\nKiloBaud KB-56" OK);
  cmd("AT+GMR","\r\nKiloBaud KB-56 Firmware 1.00" OK);
  cmd("AT+GMM=1",ERROR);
  cmd("AT+GMIQ1",ERROR);
  cmd("AT+FCLASS=?","\r\n0" OK);
  cmd("AT+FCLASS=0",OK);
  cmd("AT+FCLASS=1",ERROR);
  cmd("AT+FCLASS?","\r\n0" OK);
  cmd("AT#CLS=?","\r\n0" OK);
  cmd("AT#CLS=0",OK);
  cmd("AT#CLS=8",ERROR);
  cmd("AT#CLS?","\r\n0" OK);
  cmd("AT+GCI?","\r\n+GCI: B4" OK);
  cmd("AT+GCI=?","\r\n+GCI: (B4)" OK);
  cmd("AT+GCI=00",ERROR);
  cmd("AT+IPR?","\r\n+IPR: 57600" OK);
  cmd("AT+IPR=?","\r\n+IPR: (57600)" OK);
  cmd("AT+IPR=115200",ERROR);
  cmd("AT+IFC=?","\r\n+IFC: (0,1,2),(0,1,2)" OK);
  cmd("AT+IFC=0,0",OK);
  cmd("AT+IFC?","\r\n+IFC: 0,0" OK);
  cmd("AT+IFC=1,1",OK);
  cmd("AT+IFC?","\r\n+IFC: 1,1" OK);
  cmd("AT&K6",OK);
  cmd("AT+IFC?",ERROR);
  cmd("at+ifc=2,2",OK);
  cmd("AT+IFC=0,2",ERROR);
  cmd("AT+IFC=0,0Q1",ERROR);
  cmd("AT+IFC=3,3",ERROR);
  cmd("AT+IPR?Q1",ERROR);
  cmd("AT+UNKNOWNQ1",ERROR);
  cmd("ATQ1+IFC?",ERROR);
  cmd("AT&D0Q1+IFC?",ERROR);
  cmd("AT&D0Q1#CLS?",ERROR);
  cmd("AT",OK);
  cmd("AT+IFC?","\r\n+IFC: 2,2" OK);
  cmd("AT+IPR?","\r\n+IPR: 57600" OK);
  cmd("ATDL",ERROR);
  cmd("AT",OK);
  cmd("ATQ2X0",OK);
  cmd("ATDT08450796699","\r\nNO CARRIER\r\n");
  cmd("ATX1",OK); cmd("ATDL","\r\nNO CARRIER\r\n");
  cmd("ATX2",OK); cmd("ATDL","\r\nNO CARRIER\r\n");
  cmd("ATX3",OK); cmd("ATDL","\r\nBUSY\r\n");
  cmd("ATX4",OK); cmd("ATDL","\r\nBUSY\r\n");
  cmd("ATX5",ERROR);
  cmd("ATH",OK);
  cmd(WIN,OK);
  cmd(LOW,OK);
  puts("WINDOWS DIAGNOSTICS PASS");
  cmd(WIN,OK);
  cmd(LOW,OK);
  cmd("ATS95?","\r\n047" OK);
  cmd("ATS0?","\r\n000" OK);
  cmd("ATS7?","\r\n060" OK);
  cmd("ATS95=256",ERROR);
  cmd("ATS95=",ERROR);
  cmd("ATS31?",ERROR);
  cmd("ATS96=0",ERROR);
  cmd("ATS95?","\r\n047" OK);
  cmd("ATL0M0L1M1L2M2L3M3",OK);
  cmd("ATL4",ERROR);
  cmd("ATM4",ERROR);
  cmd("AT&D4",ERROR);
  cmd("AT&C2",ERROR);
  cmd("AT&F2",ERROR);
  cmd("AT&V1",ERROR);
  cmd("ATI8",ERROR);
  cmd("ATS95=255S95?","\r\n255" OK);
  cmd("ATS95=47",OK);
  cmd("AT&K0&K4&K5&K6&K3&K3",OK);
  cmd("AT&K2",ERROR);
  status("at$sTaTuS\r","KiloBaud KB-56",0,0,OK);
  status("A/","KiloBaud KB-56",0,0,OK);
  cmd("AT$STAT",ERROR);
  cmd("AT$STATUS?",ERROR);
  cmd("AT$STATUS=0",ERROR);
  cmd("AT$STATUSQ1",ERROR);
  cmd("ATQ1$STATUS",ERROR);
  cmd("ATD123$STATUS",ERROR);
  cmd("AT$STATUS$STATUS",ERROR);
  cmd("ATQ1","");
  status("AT$STATUS\r","KiloBaud KB-56",0,0,"");
  cmd("ATQ0V0","\r\n0\r\n");
  cmd("AT$STATUS1","\r\n4\r\n");
  status("AT$STATUS\r","KiloBaud KB-56",0,0,"\r\n0\r\n");
  cmd("ATV1",OK);
  cmd("ATH",OK);
  cmd("ATO","\r\nNO CARRIER\r\n");
  cmd("ATDT0845 079 6699","\r\nBUSY\r\n");
  cmd(DIAL,EXT);
  check(carrier);
  dtr(0);
  collect(1200);
  check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n"));
  dtr(1);
  sendall(line,"AT&V\r",5); collect(1500);
  check(strstr(reply,"E0 L3 M3") && strstr(reply,"&C1 &D2 &K3"));
  cmd("ATDL",EXT);
  check(carrier);
  dtr(0); collect(1200);
  check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n"));
  dtr(1);
  cmd("ATDT+441865123123",EXT);
  check(carrier);
  dtr(0); collect(1200);
  check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n"));
  dtr(1);
  puts("REDIAL PASS");
  puts("WINDOWS S95 AND RESULT ORDER PASS");
  cmd("ATS95=0S12=10",OK);
  online();
  unsigned char bytes[512];
  for (int i=0;i<512;i++) bytes[i]=(i+255)&255;
  echo_bytes(bytes,sizeof(bytes));
  usleep(320000);
  echo_bytes((unsigned char *)"+++x",4);
  usleep(320000);
  echo_bytes((unsigned char *)"++",2);
  usleep(320000);
  sendall(line,"+",1); usleep(60000); sendall(line,"++",2);
  collect(1400);
  check(!strcmp(reply,OK) && carrier);
  status("AT$STATUS\r","KiloBaud KB-56",1,1,OK);
  cmd("ATO",CONNECT);
  echo_bytes((unsigned char *)"RESUME",6);
  usleep(350000);
  sendall(line,"+++",3);
  collect(1400);
  check(!strcmp(reply,OK));
  cmd("ATH0",OK);
  check(!carrier);
  puts("BINARY ESCAPE RESUME HANGUP PASS");
  cmd("ATS2=255",OK); online();
  usleep(300000); echo_bytes((unsigned char *)"+++",3);
  dtr(0); collect(1200); check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n"));
  dtr(1); cmd("ATS2=43",OK);
  // A complete low/high pulse within one read must still hang up once.
  online();
  sendall(line, "\xff\x00\xff\x01",4);
  collect(1500);
  check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n"));
  puts("SHORT DTR PULSE PASS");
  cmd("AT&D0",OK); online(); dtr(0);
  echo_bytes((unsigned char *)"still online",12); check(carrier);
  dtr(1); usleep(300000); sendall(line,"+++",3); collect(1500);
  check(!strcmp(reply,OK));
  cmd("AT&D1",OK); cmd("ATO",CONNECT); dtr(0); collect(1000);
  check(carrier && !strcmp(reply,OK)); dtr(1);
  cmd("AT&D3",OK); cmd("ATO",CONNECT); dtr(0); collect(1000);
  check(!carrier && !strcmp(reply,"\r\nNO CARRIER\r\n")); dtr(1);
  cmd("ATE0","ATE0\r" OK);
  cmd("ATS12?","\r\n050" OK);
  cmd("AT&C0",OK); check(carrier);
  status("AT$STATUS\r","KiloBaud KB-56",1,0,OK);
  cmd("AT&C1",OK); check(!carrier);
  status("AT$STATUS\r","KiloBaud KB-56",0,0,OK);
  puts("STATUS PASS");
  sendall(line,"AT&V\r",5); collect(1500);
  check(strstr(reply,"E0 L2 M1") && strstr(reply,"&C1 &D2 &K3"));
  puts("DTR MODES AND CARRIER PASS");
  cmd("ATS95=3&W0",OK);
  cmd("ATS95=47L0M3&D1&W1&Y1",OK);
  struct stat a,b;
  check(!stat("/etc/tcpser/profile-0.bin",&a) && (a.st_mode&0777)==0600);
  cmd("AT&W1&Y1",OK);
  check(!stat("/etc/tcpser/profile-0.bin",&b) && a.st_ino==b.st_ino);
  cmd("AT&FE0",OK); cmd("ATS95?","\r\n000" OK);
  cmd("ATZ1",OK);
  sendall(line,"AT&V\r",5); collect(1500);
  fprintf(stderr,"%s\n",reply);
  check(strstr(reply,"E0 L0 M3") && strstr(reply,"&C1 &D1 &K3 &Y1") && strstr(reply,"S95:047") && strstr(reply,OK));
  cmd("AT&W2",ERROR);
  cmd("AT&Y2",ERROR);
  cmd("ATZ2",ERROR);
  puts("SAVE RECALL DISPLAY PASS");
  return 0;
}
