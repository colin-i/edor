#define is_uni_c

#ifdef HAVE_STDDEF_H
#include<stddef.h>
#else
#include"inc/stddef.h"
#endif

#include "top.h"

#ifdef HAVE_CURSES_H
#include<curses.h>
#else
#include"inc/main/curses.h"
#endif
#ifdef HAVE_STDLIB_H
#include<stdlib.h>
#else
#include"inc/stdlib.h"
#endif
#ifdef HAVE_STRING_H
#include<string.h>
#else
#include"inc/string.h"
#endif

#if !defined(_WIN32) && !defined(OTHER_CURSES)
#define UNI_ON
#ifdef HAVE_CURSES_H
#include<locale.h>
#else
#define LC_CTYPE 0 //glibc and bionic
#ifdef __cplusplus
extern "C"
#endif
char*setlocale(int,const char*);
#endif
#endif

#define UNI_IMPLEMENTATION
#include "uni.h"

// ă â î ș ț Ă Â Î Ș Ț
static const char*const uni_utf[uni_total]={"\xC4\x83","\xC3\xA2","\xC3\xAE","\xC8\x99","\xC8\x9B"
	,"\xC4\x82","\xC3\x82","\xC3\x8E","\xC8\x98","\xC8\x9A"};
static bool uni_term=false;//the terminal is UTF-8
static bool uni_on=false;//and the text has no raw bytes that collide with our codes

#ifdef UNI_ON
static bool uni_is_utf8(const char*s){//the name ends like .UTF-8 or .utf8
	for(;*s!='\0';s++){
		if((s[0]|0x20)=='u'&&(s[1]|0x20)=='t'&&(s[2]|0x20)=='f'){
			const char*n=s+3;
			if(*n=='-')n++;
			if(*n=='8')return true;
		}
	}
	return false;
}
#endif
void uni_init(void){
#ifdef UNI_ON
	const char*name=setlocale(LC_CTYPE,"");
	uni_term=name!=nullptr&&uni_is_utf8(name);
#endif
	uni_on=uni_term;
}
void uni_detect(const char*s,size_t n){
	for(size_t i=0;i<n;i++)if(uni_code(s[i])){uni_on=false;return;}//not UTF-8 text, leave it alone
}
static int uni_find(unsigned char a,unsigned char b){
	for(int i=0;i<uni_total;i++)
		if((unsigned char)uni_utf[i][0]==a&&(unsigned char)uni_utf[i][1]==b)return uni_first+i;
	return 0;
}
size_t uni_encode(char*s,size_t n){
	if(uni_on==false)return n;
	size_t j=0;
	for(size_t i=0;i<n;i++){
		int c=i+1<n?uni_find((unsigned char)s[i],(unsigned char)s[i+1]):0;
		if(c!=0){s[j]=(char)c;i++;}
		else s[j]=s[i];
		j++;
	}
	return j;
}
ssize_t uni_write(int f,const void*buf,size_t size){//returns size on success
	const char*s=(const char*)buf;
	size_t start=0;
	if(uni_on)for(size_t i=0;i<size;i++){
		if(uni_code(s[i])){
			if(i>start)if(write(f,s+start,i-start)!=(ssize_t)(i-start))return -1;
			if(write(f,uni_utf[(unsigned char)s[i]-uni_first],2)!=2)return -1;
			start=i+1;
		}
	}
	if(size>start)if(write(f,s+start,size-start)!=(ssize_t)(size-start))return -1;
	return (ssize_t)size;
}
static size_t uni_decode(char*d,const char*s,size_t max){//max includes the null
	size_t j=0;
	for(;*s!='\0';s++){
		if(uni_on&&uni_code(*s)){
			if(j+2>=max)break;
			memcpy(d+j,uni_utf[(unsigned char)*s-uni_first],2);j+=2;
		}else{
			if(j+1>=max)break;
			d[j++]=*s;
		}
	}
	d[j]='\0';
	return j;
}
char* uni_decode_new(const char*s){
	size_t max=2*strlen(s)+1;
	char*d=(char*)malloc(max);
	if(d)uni_decode(d,s,max);
	return d;
}
void uni_decode_inplace(char*s,size_t max){
	char*d=uni_decode_new(s);
	if(d){
		size_t n=strlen(d);
		if(n>=max)n=max-1;
		memcpy(s,d,n);s[n]='\0';
		free(d);
	}
}
bool uni_casecmp(char a,char b){
	if(uni_code(a)&&uni_code(b)){
		int d=(unsigned char)a-(unsigned char)b;
		return d==uni_half||d==-uni_half;
	}
	return false;
}

int uni_wgetch(WINDOW*w){
	int c=wgetch(w);
	if(uni_on&&(c==0xC3||c==0xC4||c==0xC8)){
		int d=wgetch(w);
		if(d!=ERR){
			int code=d<0x100?uni_find((unsigned char)c,(unsigned char)d):0;
			if(code!=0)return code;
			ungetch(d);
		}
	}
	return c;
}
int uni_waddch(WINDOW*w,chtype c){
	//a signed char code arrives sign extended
	if(uni_on&&(c<0x100||c>=(chtype)-0x80)&&uni_code(c))
		return waddstr(w,uni_utf[(unsigned char)c-uni_first]);
	return waddch(w,c);
}
int uni_waddnstr(WINDOW*w,const char*s,int n){
	size_t len=0;
	while((n<0||len<(size_t)n)&&s[len]!='\0')len++;
	size_t start=0;int r=0;
	if(uni_on)for(size_t i=0;i<len;i++){
		if(uni_code(s[i])){
			if(i>start)waddnstr(w,s+start,(int)(i-start));
			r=waddstr(w,uni_utf[(unsigned char)s[i]-uni_first]);
			start=i+1;
		}
	}
	if(len>start)r=waddnstr(w,s+start,(int)(len-start));
	return r;
}
//one byte per cell, from the cursor, without moving it
int uni_winnstr(WINDOW*w,char*s,int n){
	if(uni_on){
		//curses gives UTF-8 here, a cell is up to 2 bytes
		int max=2*(n+1);
		char*d=(char*)malloc((size_t)max+1);
		if(d){
			int got=winnstr(w,d,max);
			size_t len=uni_encode(d,got>0?(size_t)got:0);
			if(len>(size_t)n)len=(size_t)n;
			memcpy(s,d,len);s[len]='\0';
			free(d);
			return (int)len;
		}
	}
	return winnstr(w,s,n);
}
