// dharaos network driver - e1000 wala
// qemu me -device e1000 lagana padta hai warna card milega hi nahi
#include "net.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

static inline u32 inl(u16 port){ u32 r; asm volatile("inl %1,%0":"=a"(r):"Nd"(port)); return r; }
static inline void outl(u16 port,u32 val){ asm volatile("outl %0,%1"::"a"(val),"Nd"(port)); }

// pci config padhne ke liye
u32 pci_read(int bus,int slot,int off){
    outl(0xCF8, 0x80000000 | (bus<<16) | (slot<<11) | off);
    return inl(0xCFC);
}
void pci_write(int bus,int slot,int off,u32 val){
    outl(0xCF8, 0x80000000 | (bus<<16) | (slot<<11) | off);
    outl(0xCFC, val);
}

volatile u32 *nic;      // mmio base, pehle mai galti se inl/outl use kar raha tha
u8 my_mac[6];
int net_ok = 0;
char *net_msg = "net band hai";
char net_response[4096];

#define REG(x) nic[(x)/4]

// descriptor, intel manual page 13 se liya hai
struct e1000_desc {
    volatile u32 addr_lo;
    volatile u32 addr_hi;
    volatile u16 length;
    volatile u16 cso;
    volatile u8 cmd;
    volatile u8 status;
    volatile u8 css;
    volatile u16 special;
} __attribute__((packed));

struct e1000_desc rx_ring[16] __attribute__((aligned(16)));
struct e1000_desc tx_ring[16] __attribute__((aligned(16)));
u8 rx_buf[16][2048];
u8 tx_buf[16][2048];
int rx_pos = 0;
int tx_pos = 0;

void small_delay(){
    for(volatile int i=0;i<1000000;i++);
}

char *net_status(){ return net_msg; }
int net_ready(){ return net_ok; }

void net_init(){
    u32 bar = 0;
    // pura pci ghum ke e1000 dhundo, id 8086:100e hota hai
    for(int bus=0; bus<8 && bar==0; bus++){
        for(int slot=0; slot<32; slot++){
            u32 id = pci_read(bus, slot, 0);
            if(id == 0x100e8086 || id == 0x100f8086){
                bar = pci_read(bus, slot, 0x10) & ~0xf;
                // bus master on karna padta hai warna dma nahi hoga, 2 din atka tha isme
                u32 cmd = pci_read(bus, slot, 0x04);
                pci_write(bus, slot, 0x04, cmd | 0x06);
                break;
            }
        }
    }
    if(bar == 0){ net_msg = "e1000 nahi mila"; return; }

    nic = (volatile u32*)bar;
    REG(0x00) = 0x04000000;   // reset
    small_delay();
    REG(0x00) |= 0x40;

    // mac reset ke BAAD padhna hai, pehle padha to 00:00 aata hai
    u32 low = REG(0x5400);
    u32 high = REG(0x5404);
    my_mac[0]=low; my_mac[1]=low>>8; my_mac[2]=low>>16; my_mac[3]=low>>24;
    my_mac[4]=high; my_mac[5]=high>>8;

    for(int i=0;i<16;i++){
        rx_ring[i].addr_lo = (u32)rx_buf[i];
        rx_ring[i].addr_hi = 0;
        rx_ring[i].status = 0;
        tx_ring[i].addr_lo = (u32)tx_buf[i];
        tx_ring[i].addr_hi = 0;
        tx_ring[i].status = 1;
    }
    // rx setup
    REG(0x2800) = (u32)rx_ring;
    REG(0x2804) = 0;
    REG(0x2808) = 16*16;
    REG(0x2810) = 0;
    REG(0x2818) = 15;
    REG(0x100) = 0x8002; // receive on + broadcast

    // tx setup
    REG(0x3800) = (u32)tx_ring;
    REG(0x3804) = 0;
    REG(0x3808) = 16*16;
    REG(0x3810) = 0;
    REG(0x3818) = 0;
    REG(0x400) = 0x4003fa;
    REG(0x410) = 0x60200a;

    net_ok = 1;
    net_msg = "e1000 ready hai";
}

// ---- yaha se packet bhejna / lena ----
int send_pkt(u8 *data, int len){
    u8 *buf = tx_buf[tx_pos];
    for(int i=0;i<len;i++) buf[i]=data[i];
    tx_ring[tx_pos].length = len;
    tx_ring[tx_pos].cmd = 0x0b; // eop + ifcs + rs
    tx_ring[tx_pos].status = 0;
    int old = tx_pos;
    tx_pos = (tx_pos+1) % 16;
    REG(0x3818) = tx_pos;
    // card bhej de tab tak ruko, zyada der lage to chod do
    for(int t=0;t<100000;t++) if(tx_ring[old].status & 1) return 1;
    return 0;
}

// packet aaya to length milega, nahi to 0
int recv_pkt(u8 *out){
    if(!(rx_ring[rx_pos].status & 1)) return 0;
    int len = rx_ring[rx_pos].length;
    for(int i=0;i<len;i++) out[i]=rx_buf[rx_pos][i];
    rx_ring[rx_pos].status = 0;
    REG(0x2818) = rx_pos;
    rx_pos = (rx_pos+1) % 16;
    return len;
}

u16 swap16(u16 x){ return (x<<8)|(x>>8); }
u32 swap32(u32 x){ return (x<<24)|((x&0xff00)<<8)|((x>>8)&0xff00)|(x>>24); }

u16 checksum(u8 *data, int len){
    u32 sum=0;
    for(int i=0;i+1<len;i+=2) sum += (data[i]<<8)|data[i+1];
    if(len%2) sum += data[len-1]<<8;
    while(sum>>16) sum = (sum&0xffff)+(sum>>16);
    return ~sum;
}

u8 my_ip[4] = {10,0,2,15};       // qemu default
u8 gw_ip[4] = {10,0,2,2};
u8 gw_mac[6];
int gw_found = 0;

int arp_gateway(){
    u8 pkt[42];
    for(int i=0;i<6;i++){ pkt[i]=0xff; pkt[6+i]=my_mac[i]; }
    pkt[12]=0x08; pkt[13]=0x06;
    pkt[14]=0; pkt[15]=1; pkt[16]=0x08; pkt[17]=0;
    pkt[18]=6; pkt[19]=4; pkt[20]=0; pkt[21]=1; // request
    for(int i=0;i<6;i++) pkt[22+i]=my_mac[i];
    for(int i=0;i<4;i++) pkt[28+i]=my_ip[i];
    for(int i=0;i<6;i++) pkt[32+i]=0;
    for(int i=0;i<4;i++) pkt[38+i]=gw_ip[i];
    send_pkt(pkt,42);

    u8 in[2048];
    for(int t=0;t<500000;t++){
        int len = recv_pkt(in);
        if(len>=42 && in[12]==0x08 && in[13]==0x06 && in[21]==2){
            for(int i=0;i<6;i++) gw_mac[i]=in[22+i];
            gw_found=1;
            net_msg="gateway mil gaya";
            return 1;
        }
    }
    net_msg="arp reply nahi aaya";
    return 0;
}

// tcp packet banane ka jugaad, har baar pura header likhna padta tha
u8 server_ip[4] = {93,184,216,34}; // example.com, dns abhi nahi banaya
u32 my_seq = 1000;
u32 srv_seq = 0;

int tcp_send(u8 flags, char *data, int dlen){
    u8 pkt[1500];
    for(int i=0;i<6;i++){ pkt[i]=gw_mac[i]; pkt[6+i]=my_mac[i]; }
    pkt[12]=0x08; pkt[13]=0x00;
    int total = 20+20+dlen;
    pkt[14]=0x45; pkt[15]=0;
    pkt[16]=total>>8; pkt[17]=total;
    pkt[18]=0; pkt[19]=1; pkt[20]=0x40; pkt[21]=0;
    pkt[22]=64; pkt[23]=6; pkt[24]=0; pkt[25]=0;
    for(int i=0;i<4;i++){ pkt[26+i]=my_ip[i]; pkt[30+i]=server_ip[i]; }
    u16 c = checksum(pkt+14,20);
    pkt[24]=c>>8; pkt[25]=c;
    // tcp header
    pkt[34]=0xc0; pkt[35]=0x00; // port 49152
    pkt[36]=0; pkt[37]=80;
    u32 s=swap32(my_seq); for(int i=0;i<4;i++) pkt[38+i]=((u8*)&s)[i];
    u32 a=swap32(srv_seq); for(int i=0;i<4;i++) pkt[42+i]=((u8*)&a)[i];
    pkt[46]=0x50; pkt[47]=flags;
    pkt[48]=0x20; pkt[49]=0; pkt[50]=0; pkt[51]=0; pkt[52]=0; pkt[53]=0;
    for(int i=0;i<dlen;i++) pkt[54+i]=data[i];
    // tcp checksum me pseudo header bhi jata hai, ye bhul gaya tha pehle
    u8 tmp[1500]; int tp=0;
    for(int i=0;i<4;i++) tmp[tp++]=my_ip[i];
    for(int i=0;i<4;i++) tmp[tp++]=server_ip[i];
    tmp[tp++]=0; tmp[tp++]=6; tmp[tp++]=(20+dlen)>>8; tmp[tp++]=(20+dlen);
    for(int i=0;i<20+dlen;i++) tmp[tp++]=pkt[34+i];
    c = checksum(tmp,tp);
    pkt[50]=c>>8; pkt[51]=c;
    return send_pkt(pkt,14+total);
}

char *net_fetch_example(){
    net_response[0]=0;
    if(!net_ok) net_init();
    if(!net_ok) return net_msg;
    if(!gw_found && !arp_gateway()) return net_msg;

    my_seq=1000; srv_seq=0;
    tcp_send(0x02,0,0); // SYN
    u8 in[2048]; int got=0;
    for(int t=0;t<800000 && !got;t++){
        int len=recv_pkt(in);
        if(len>54 && in[23]==6 && in[47]==0x12){ // SYN+ACK
            srv_seq = swap32(*(u32*)(in+42))+1;
            got=1;
        }
    }
    if(!got){ net_msg="server ne jawab nahi diya"; return net_msg; }
    my_seq++;
    tcp_send(0x10,0,0); // ACK

    char *req="GET / HTTP/1.0\r\nHost: example.com\r\n\r\n";
    int rlen=0; while(req[rlen]) rlen++;
    tcp_send(0x18,req,rlen);
    my_seq+=rlen;

    int pos=0;
    for(int t=0;t<2000000;t++){
        int len=recv_pkt(in);
        if(len>54 && in[23]==6){
            int hlen=((in[46]>>4)*4);
            int dlen=len-14-20-hlen;
            if(dlen>0){
                for(int i=0;i<dlen && pos<4000;i++)
                    net_response[pos++]=in[14+20+hlen+i];
                net_response[pos]=0;
                srv_seq+=dlen;
                tcp_send(0x10,0,0);
                if(pos>500) break; // pura page nahi chahiye abhi
            }
            if(in[47]&1) break; // FIN
        }
    }
    if(pos==0) return "page khali aaya";
    net_msg="page aa gaya";
    return net_response;
}
