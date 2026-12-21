#pragma once
#include <stddef.h>
#include <stdint.h>

// Extract unique valid magnet/ed2k file links from UTF-8 text, one per line.
// Surrounding prose, whitespace, duplicates and trailing punctuation are removed.
static inline int jd_mf_lower(int c){return c>='A'&&c<='Z'?c+('a'-'A'):c;}
static inline int jd_mf_eq(const unsigned char *p,size_t n,const char *s,size_t m){
    if(n!=m)return 0;
    for(size_t i=0;i<n;i++)if(jd_mf_lower(p[i])!=jd_mf_lower((unsigned char)s[i]))return 0;
    return 1;
}
static inline int jd_mf_hex(unsigned char c){return (c>='0'&&c<='9')||(jd_mf_lower(c)>='a'&&jd_mf_lower(c)<='f');}
static inline int jd_mf_base32(unsigned char c){c=(unsigned char)jd_mf_lower(c);return (c>='a'&&c<='z')||(c>='2'&&c<='7');}
static inline uint32_t jd_mf_cp(const unsigned char *s,size_t n,size_t i,size_t *w){
    unsigned char a=s[i];*w=1;
    if(a<0x80)return a;
    if(a>=0xc2&&a<=0xdf&&i+1<n&&(s[i+1]&0xc0)==0x80){*w=2;return ((uint32_t)(a&31)<<6)|(s[i+1]&63);}
    if(a>=0xe0&&a<=0xef&&i+2<n&&(s[i+1]&0xc0)==0x80&&(s[i+2]&0xc0)==0x80){
        uint32_t c=((uint32_t)(a&15)<<12)|((uint32_t)(s[i+1]&63)<<6)|(s[i+2]&63);
        if(c>=0x800&&(c<0xd800||c>0xdfff)){*w=3;return c;}
    }
    if(a>=0xf0&&a<=0xf4&&i+3<n&&(s[i+1]&0xc0)==0x80&&(s[i+2]&0xc0)==0x80&&(s[i+3]&0xc0)==0x80){
        uint32_t c=((uint32_t)(a&7)<<18)|((uint32_t)(s[i+1]&63)<<12)|((uint32_t)(s[i+2]&63)<<6)|(s[i+3]&63);
        if(c>=0x10000&&c<=0x10ffff){*w=4;return c;}
    }
    return UINT32_MAX;
}
static inline int jd_mf_stop(uint32_t c){
    return c<=0x20||(c>=0x7f&&c<=0x9f)||c==0xa0||c==0x1680||
           (c>=0x2000&&c<=0x200a)||c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000;
}
static inline int jd_mf_tail(uint32_t c){
    if(c=='.'||c==','||c==';'||c=='!'||c=='?'||c==':'||c=='\''||c=='"'||c==')'||c==']'||c=='}'||c=='>')return 1;
    if(c==0x00b7||(c>=0x2000&&c<=0x206f)||(c>=0x2e00&&c<=0x2e7f)||
       (c>=0x3000&&c<=0x303f)||(c>=0xfe00&&c<=0xfe6f)||
       (c>=0xff01&&c<=0xff0f)||(c>=0xff1a&&c<=0xff20)||
       (c>=0xff3b&&c<=0xff40)||(c>=0xff5b&&c<=0xff65)||
       (c>=0x2190&&c<=0x2bff)||(c>=0x2600&&c<=0x27bf)||
       (c>=0x1f000&&c<=0x1faff))return 1;
    return 0;
}
static inline uint32_t jd_mf_pair(uint32_t c){
    switch(c){case ')':return '(';case ']':return '[';case '}':return '{';case '>':return '<';
      case 0x3009:return 0x3008;case 0x300b:return 0x300a;case 0x300d:return 0x300c;case 0x300f:return 0x300e;
      case 0x3011:return 0x3010;case 0x3015:return 0x3014;case 0x3017:return 0x3016;case 0x3019:return 0x3018;
      case 0x301b:return 0x301a;case 0xff09:return 0xff08;case 0xff3d:return 0xff3b;case 0xff5d:return 0xff5b;
      default:return 0;}
}
static inline int jd_mf_balanced_closer(const unsigned char *s,size_t a,size_t end,uint32_t close){
    uint32_t open=jd_mf_pair(close);if(!open)return 0;int balance=0;
    for(size_t i=a;i<end;){size_t w=0;uint32_t c=jd_mf_cp(s,end,i,&w);if(c==UINT32_MAX)return 0;if(c==open)balance++;else if(c==close)balance--;i+=w;}
    return balance>0;
}
static inline int jd_mf_boundary(const unsigned char *s,size_t a,size_t at,uint32_t c){
    if(c==','||c==';'||c=='!'||c=='?'||c=='\''||c=='"'||c=='<'||c=='>')return 1;
    if(jd_mf_pair(c))return !jd_mf_balanced_closer(s,a,at,c);
    return c==0x2018||c==0x2019||c==0x201c||c==0x201d||c==0x2026||c==0x3001||c==0x3002||
           c==0x3009||c==0x300b||c==0x300d||c==0x300f||c==0x3011||c==0x3015||c==0x3017||
           c==0x3019||c==0x301b||c==0xff01||c==0xff0c||c==0xff1a||c==0xff1b||c==0xff1f;
}
static inline size_t jd_mf_prev(const unsigned char *s,size_t begin,size_t end){
    size_t i=end-1;while(i>begin&&(s[i]&0xc0)==0x80)i--;return i;
}
static inline int jd_mf_percent_ok(const unsigned char *s,size_t a,size_t b){
    for(size_t i=a;i<b;i++)if(s[i]=='%'){
        if(i+2>=b||!jd_mf_hex(s[i+1])||!jd_mf_hex(s[i+2]))return 0;i+=2;
    }
    return 1;
}
static inline int jd_mf_xt_hash(const unsigned char *s,size_t n){
    unsigned char v[256];size_t m=0;
    for(size_t i=0;i<n;i++){
        unsigned char c=s[i];
        if(c=='%'){
            if(i+2>=n||!jd_mf_hex(s[i+1])||!jd_mf_hex(s[i+2]))return 0;
            int a=s[i+1],b=s[i+2];a=jd_mf_lower(a);b=jd_mf_lower(b);
            a=a<='9'?a-'0':a-'a'+10;b=b<='9'?b-'0':b-'a'+10;
            c=(unsigned char)((a<<4)|b);i+=2;
        }
        if(m>=sizeof(v))return 0;v[m++]=c;
    }
    if(m>=9&&jd_mf_eq(v,9,"urn:btih:",9)){
        size_t z=m-9;if(z==40){for(size_t i=9;i<m;i++)if(!jd_mf_hex(v[i]))return 0;return 1;}
        if(z==32){for(size_t i=9;i<m;i++)if(!jd_mf_base32(v[i]))return 0;return 1;}
    }
    if(m==77&&jd_mf_eq(v,13,"urn:btmh:1220",13)){
        for(size_t i=13;i<m;i++)if(!jd_mf_hex(v[i]))return 0;return 1;
    }
    return 0;
}
static inline int jd_mf_valid_xt(const unsigned char *s,size_t a,size_t b){
    if(b-a<8||!jd_mf_eq(s+a,7,"magnet:",7)||s[a+7]!='?')return 0;
    size_t p=a+8;
    while(p<b){
        while(p<b&&(s[p]=='&'||s[p]==';'))p++;
        size_t q=p;while(q<b&&s[q]!='&'&&s[q]!=';')q++;
        size_t eq=p;while(eq<q&&s[eq]!='=')eq++;
        if(eq<q&&jd_mf_eq(s+p,eq-p,"xt",2)&&jd_mf_xt_hash(s+eq+1,q-eq-1))return 1;
        p=q+1;
    }
    return 0;
}
static inline size_t jd_mf_kind(const unsigned char *s,size_t n,size_t i){
    if(i+8<=n&&jd_mf_eq(s+i,8,"magnet:?",8))return 8;
    if(i+7<=n&&jd_mf_eq(s+i,7,"ed2k://",7))return 7;
    return 0;
}
static inline size_t jd_mf_find(const unsigned char *s,size_t p,size_t n,unsigned char c){while(p<n&&s[p]!=c)p++;return p;}
static inline int jd_mf_ed2k(const unsigned char *s,size_t n,size_t a,size_t *end){
    static const char prefix[]="ed2k://|file|";
    if(a+sizeof(prefix)-1>n||!jd_mf_eq(s+a,sizeof(prefix)-1,prefix,sizeof(prefix)-1))return 0;
    size_t p=a+sizeof(prefix)-1,name=p,bar=jd_mf_find(s,p,n,'|');
    if(bar==n||bar==name)return 0;
    for(size_t i=name;i<bar;){size_t w=0;uint32_t c=jd_mf_cp(s,n,i,&w);if(c==UINT32_MAX||c<0x20||(c>=0x7f&&c<=0x9f)||c==0x2028||c==0x2029)return 0;i+=w;}
    p=bar+1;size_t size=p;bar=jd_mf_find(s,p,n,'|');if(bar==n||bar==size)return 0;
    for(size_t i=size;i<bar;i++)if(s[i]<'0'||s[i]>'9')return 0;
    p=bar+1;size_t hash=p;bar=jd_mf_find(s,p,n,'|');
    if(bar==n||bar-hash!=32)return 0;
    for(size_t i=hash;i<bar;i++)if(!jd_mf_hex(s[i]))return 0;
    if(bar+1>=n||s[bar+1]!='/')return 0;
    *end=bar+2;return 1;
}
static inline int jd_mf_duplicate(const char *out,size_t used,const unsigned char *s,size_t a,size_t b){
    size_t p=0,len=b-a;
    while(p<used){size_t q=p;while(q<used&&out[q]!='\n')q++;if(q-p==len){size_t k=0;while(k<len&&((unsigned char)out[p+k])==s[a+k])k++;if(k==len)return 1;}p=q+1;}
    return 0;
}
static inline int jd_filter_magnet(const char *input,size_t n,char *output,size_t cap,size_t *written){
    if(!input||!output||!written||n<8||n>65536)return 0;
    const unsigned char *s=(const unsigned char*)input;size_t used=0;int found=0;
    for(size_t i=0;i<n;){
        size_t kind=jd_mf_kind(s,n,i);if(!kind){i++;continue;}
        size_t end=i;
        if(kind==7){if(!jd_mf_ed2k(s,n,i,&end)){i++;continue;}}
        else{
            end=i+kind;
            while(end<n){if(end>i&&jd_mf_kind(s,n,end))break;size_t w=0;uint32_t c=jd_mf_cp(s,n,end,&w);if(c==UINT32_MAX)return 0;if(jd_mf_stop(c)||jd_mf_boundary(s,i,end,c))break;end+=w;}
            size_t trimmed=end;
            while(trimmed>i+kind){size_t prev=jd_mf_prev(s,i+kind,trimmed),w=0;uint32_t c=jd_mf_cp(s,trimmed,prev,&w);if(c==UINT32_MAX||prev+w!=trimmed)return 0;if(jd_mf_balanced_closer(s,i,prev,c)||!jd_mf_tail(c))break;trimmed=prev;}
            end=trimmed;
            if(end-i>32768||!jd_mf_percent_ok(s,i,end)||!jd_mf_valid_xt(s,i,end)){i=end>i?end:i+1;continue;}
        }
        size_t len=end-i;
        if(len&&!jd_mf_duplicate(output,used,s,i,end)){
            size_t need=len+(used?1:0);if(need>cap-used)return 0;
            if(used)output[used++]='\n';for(size_t k=0;k<len;k++)output[used++]=(char)s[i+k];found=1;
        }
        i=end>i?end:i+1;
    }
    if(!found||used+1>cap)return 0;output[used]='\0';*written=used;return 1;
}

