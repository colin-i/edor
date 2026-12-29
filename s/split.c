#define is_split_c
#ifdef HAVE_MEMMEM //example at msys
#	ifndef _GNU_SOURCE //example on arm64
#	define _GNU_SOURCE
#	endif
#endif

#ifdef HAVE_STDDEF_H
#include<stddef.h>
#else
#include"inc/stddef.h"
#endif

#include "top.h" //bool,nullptr,etc

#ifdef HAVE_FCNTL_H
#include<fcntl.h>
#else
#include"inc/fcntl.h"
#endif
#ifdef HAVE_ERRNO_H
#include<errno.h>
#else
#include"inc/split/errno.h"
#endif
#ifdef HAVE_STDIO_H
#include<stdio.h>
#else
#include"inc/stdio.h"
#endif
#ifdef HAVE_STDLIB_H
#include<stdlib.h>
#else
#include"inc/split/stdlib.h"
#endif
#ifdef HAVE_STRING_H
#include<string.h>
#else
#include "inc/split/string.h"
#endif
#ifdef HAVE_UNISTD_H
#include<unistd.h>
#else
#include"inc/split/unistd.h"
#endif

#include "def.h"
#define UNI_NO_CURSES
#include "uni.h"

bool splits_flag;
split_char split_reminder_c;

char*sdelimiter;
char*esdelimiter;
char* sdelimiter_new;
char* esdelimiter_new;
char*split_out;
char*split_out_new;
char*split_extension;
char*split_extension_new;
char*split_outext;
char*split_outext_new;
char*split_outformatext;
char*split_outformatext_new;
char*escape_delims;
char*escape_delims_new;
char*split_frameext;
char*split_frameext_new;
char*split_dboardext;
char*split_dboardext_new;

//char*fulldelim;
//unsigned short fulldelim_size;
static bar_byte sdelimiter_size;
static bar_byte esdelimiter_size;

static char*split_out_alloc1;
static char*split_out_alloc2;
static char*split_out_path1;//alloc1
static char*split_out_path2;//alloc2 and in second init is going to alloc1
static char*split_out_path3;//alloc1
static char*split_out_path4;//alloc2
static bar_byte split_out_size1;//split_out
static size_t split_out_size2;

static int split_out_file;
static int split_out_formatfile;
static int split_out_dboardfile;//-1 when split_dboardext is "" (feature off)

//directory basenames already written to split_out_dboardfile for the file currently
//being split-written, so each one is listed once. reset in split_write_init, freed in
//split_write_free.
static char**dboard_dirs;
static size_t dboard_dirs_count;
static size_t dboard_dirs_cap;

static char*split_out_root;
static size_t split_out_root_len;
static int*dboard_files;

static char last_escape_char;
static char*last_split_end;//init at split_write_init
static char last_escape_char_store;//no init required

//directory part of the module file currently being read or written (e.g. "dir/" from
//"dir/a.oac"), used so that filenames referenced *inside* the module (a.as, split
//outputs, etc.) are resolved relative to the module file's own location instead of
//the process cwd. each side owns it directly from the filename it already receives as
//a parameter: split_grab() sets/frees it around the read, split_write_init()/
//split_write_free() set/free it around the write. read and write never overlap in
//time, so one variable safely serves both.
static char*dir_prefix=nullptr;
static size_t dir_prefix_len;

static bool is_absolute_path(char*path){
	if(*path==path_separator)return true;
#ifdef MKDIR_1ARG //windows: also absolute if it starts with a drive letter, e.g. C:\ or C:/
	if(path[0]!='\0'&&path[1]==':')return true;
#endif
	return false;
}
//fills *prefix/*prefix_len from filename's directory part (up to and including the
//last path_separator). caller is responsible for freeing the previous value, if any,
//before calling this again -- see dir_prefix's own free-after-use call sites.
bool split_dir_prefix(char*filename){
	char*sep=strrchr(filename,path_separator);
	if(sep){
		size_t len=sep-filename+1;
		char*p=(char*)malloc(len+1);
		if(p){
			memcpy(p,filename,len);
			p[len]='\0';
			dir_prefix=p;dir_prefix_len=len;
		}else{//alloc failed
			return false;
		}
	}
	return true;
}
//resolves 'name' against a given prefix when 'name' is relative and a prefix is set.
static char* resolve_path_with_prefix(char*name){
	if(!dir_prefix||is_absolute_path(name))return name;
	size_t tlen=strlen(name);
	char*full=(char*)malloc(dir_prefix_len+tlen+1);
	if(full){
		memcpy(full,dir_prefix,dir_prefix_len);
		memcpy(full+dir_prefix_len,name,tlen+1);
	}
	return full;
}

typedef struct{
	int file;
	off_t size;
}filedata;

static void filesfree(filedata*files){
	for(size_t i=0;files[i].file!=-1;i++)close(files[i].file);
	free(files);
}
static void split_error(){
	puts("Splits are activated and the syntax is wrong or a split file can't be taken. Disable splits (open without a file and follow the help).");
}
static void split_error_free(filedata*files){
	filesfree(files);
	split_error();
}
static void split_add(char**text,char*next,char**newtext,size_t*remaining_size){
	size_t dif=next-*text;
	memcpy(*newtext,*text,dif);
	*text+=dif;*newtext+=dif;*remaining_size-=dif;
}

#ifdef MKDIR_1ARG
#include <fileapi.h>
char *realpath(const char* path, char * resolved_path){
	DWORD sz=GetFullPathName(path,0,(NULL),(NULL));
	if(sz!=0){
		char*p=(char*)malloc(sz);
		if(p){//!=nullptr
			GetFullPathName(path,sz,p,(NULL));
			return p;
		}
	}
	return nullptr;
}
#endif
#ifndef HAVE_MEMMEM
void *memmem(const void*haystack,size_t haystack_len,const void*needle,size_t needle_len){//same as in headless
	for (char *h =(char*) haystack;
	     haystack_len >= needle_len;
	     h++, haystack_len--) {
		if (memcmp(h,needle,needle_len)==0) return h;
	}
	return nullptr;
}
#endif

static char* real_path(char*pathname){
	char*a=realpath(pathname,nullptr);
	if(a==nullptr&&errno==ENOENT){//is a New Path
		size_t sz=strlen(pathname);
		char*b=pathname+sz;
		while(pathname!=b){
			b--;
			if(*b==path_separator){
				*b='\0';
				a=realpath(pathname,nullptr);
				*b=path_separator;
				if(a){//!=nullptr
					b++;
					break;
				}else if(errno!=ENOENT)return nullptr;
			}
		}
		if(a==nullptr){
			a=realpath(".",nullptr);//realpath "" is (null)
			if(a==nullptr)return nullptr;
		}
		size_t left=strlen(a);
		size_t left_and_center=left+1;
		size_t right=strlen(b)+1;
		char*c=(char*)realloc(a,left_and_center+right);
		if(c){//!=nullptr
			c[left]=path_separator;
			memcpy(c+left_and_center,b,right);
			return c;
		}
		free(a);
		return nullptr;
	}
	return a;
}
//0 errors, 1 yes no mix, 2 yes and mix the split_out is at realpath dirname or in an ancestor folder
static split_char split_conditions_out(char*filename,bool free_paths,bool no_ancestors){
	if(*split_out!='\0'){
		split_out_alloc1=real_path(filename);
		if(split_out_alloc1){//!=nullptr
			size_t s=strlen(split_out_alloc1);
			split_out_path1=split_out_alloc1+s;
			split_out_path2=split_out_path1;
			while(split_out_alloc1!=split_out_path2){
				split_out_path2--;if(*split_out_path2==path_separator){
					split_out_size1=strlen(split_out)+1;
					split_out_path3=split_out_path2+1;
					size_t size=split_out_path3-split_out_alloc1;
					split_out_size2=size+split_out_size1;
					split_out_alloc2=(char*)malloc(split_out_size2);//this at maximum but can be smaller if two ancestors until match
					if(split_out_alloc2){//!=nullptr
						memcpy(split_out_alloc2,split_out_alloc1,size);
						char*d=split_out_alloc2-1;//also, look in root
						split_out_path4=split_out_alloc2+(split_out_path2-split_out_alloc1);
						split_out_path2=split_out_path4;//this is for split write to not loop again there
						while(d!=split_out_path4){
							if(*split_out_path4==path_separator){
								memcpy(split_out_path4+1,split_out,split_out_size1);
								if(access(split_out_alloc2,W_OK)==0){
									//special cases with bad overwrites:
									//	1. split out is the same folder: out and main file will collide. change split out folder
									//	2. split out is another folder: out and a split can collide. change the split location
									//	3. a split is same as main file will be a collision. change the split location
									//	4. two same splits will be a collision
									//		can be tolerated if one is equal or included. else change the split location
									//anyway, who will wrong these? don't write extra code for the moment
									if(free_paths/*true*/){
										free(split_out_alloc1);
										free(split_out_alloc2);
									}
									return split_yes_mix;
								}
								if(no_ancestors)break;//this is .oacf case to not search ancestors, it is stated that mode is not working with ancestors
								split_out_path2=split_out_path4;//this is for split write to not loop again there
							}
							split_out_path4--;
						}
						free(split_out_alloc1);free(split_out_alloc2);
						return split_yes_mixless;
					}
					free(split_out_alloc1);
					return split_err;
				}
			}
			free(split_out_alloc1);
		}else if(errno==EACCES)return split_yes_mixless;
		return split_err;
	}
	return split_yes_mixless;
}
split_char split_conditions(char*filename,bool free_paths){
	if(splits_flag/*true*/){
		if(is_extension_ok(split_extension,filename)/*true*/){
			return split_conditions_out(filename,free_paths,false);
		}
	}
	if(is_extension_ok_strict(split_dboardext,filename)/*true*/){//dashboard(.oacd): ignores splits_flag, but never mix.
		return split_yes_mixless;//skip the split_out folder lookup entirely
	}
	if(is_extension_ok_strict(split_frameext,filename)/*true*/){//.oacf ignores splits_flag, always split-parsed.
		return split_conditions_out(filename,free_paths,true);
	}
	return split_no;
}

//false on errors
static bool split_grab_impl(char**p_text,size_t*p_size){
	if(split_reminder_c!=split_err){
		if(split_reminder_c!=split_no){// yes_mixless or yes_mix
			char*text;size_t size;int cmp;char*next;
			char a=*sdelimiter;
			bar_byte sdelimsize=strlen(sdelimiter);//also at file read only one byte for size
			bar_byte esdelimsize=strlen(esdelimiter);//same from preferences

			//calculate number of explodes
			size_t explodes=0;
			text=*p_text;size=*p_size;
			do{
				next=(char*)memchr(text,a,size);
				if(next==nullptr)break;
				next++;size-=next-text;
				if(size<=(sdelimsize-1))break;  //both are unsigned, don't know why rpmbuild is saying sdelimsize-1 is int
				cmp=memcmp(next,sdelimiter+1,sdelimsize-1);
				text=next+(sdelimsize-1);size-=text-next;
				if(cmp!=0)continue;

				next=(char*)memchr(text,a,size);
				if(next==nullptr){split_error();return false;}
				next++;size-=next-text;
				if(size<(sdelimsize-1)){split_error();return false;} //can be equal and is last char of the file //rpmbuild warning
				cmp=memcmp(next,sdelimiter+1,sdelimsize-1);
				if(cmp!=0){split_error();return false;}//it looks like the delimiter chars can't be in filename chars
				text=next+(sdelimsize-1);size-=text-next;

				explodes++;
			}while(true);
			if(explodes!=0){
				filedata*files=(filedata*)malloc(sizeof(filedata)*(explodes+1));//+1 because decided to not global store number of explodes
				if(files){//!=nullptr
					files[0].file=-1;
					explodes=0;

					//final size
					size_t calculated_new_size=0;
					text=*p_text;size=*p_size;
					unsigned short calculated_fixed=(2*esdelimsize)+ln_term_sz-sdelimsize;
					do{
						size_t dif;

						next=(char*)memchr(text,a,size);
						if(next==nullptr)break;
						next++;dif=next-text;size-=dif;calculated_new_size+=dif;
						if(size<=(sdelimsize-1))break; //rpmbuild warning
						cmp=memcmp(next,sdelimiter+1,sdelimsize-1);
						text=next+(sdelimsize-1);dif=text-next;size-=dif;calculated_new_size+=dif;
						if(cmp!=0)continue;
						//calculated_new_size-=sdelimsize;//we are using another marker at view

						next=(char*)memchr(text,a,size);
						*next='\0';
						char*path=resolve_path_with_prefix(text);
						int f=path?open(path,O_RDONLY):-1;
						if(dir_prefix&&path)free(path);
						if(f==-1){split_error_free(files);return false;}
						files[explodes].file=f;
						off_t sz=lseek(f,0,(SEEK_END));
						if(sz==-1){split_error_free(files);return false;}
						files[explodes].size=sz;
						explodes++;
						files[explodes].file=-1;
						*next=a;

						dif=next-text;
						text=next+sdelimsize;
						size-=dif+sdelimsize;
						calculated_new_size+=dif+sz+calculated_fixed;
					}while(true);
					calculated_new_size+=size;

					char* newtext=(char*)malloc(calculated_new_size);
					if(newtext==nullptr){filesfree(files);return false;}

					//substitutions
					text=*p_text;size=*p_size;explodes=0;
					char*cursor=newtext;
					do{
						next=(char*)memchr(text,a,size);
						if(next==nullptr)break;
						split_add(&text,next,&cursor,&size);

						if(size<=sdelimsize)break;
						cmp=memcmp(next+1,sdelimiter+1,sdelimsize-1);
						next+=sdelimsize;
						if(cmp!=0){
							split_add(&text,next,&cursor,&size);
							continue;
						}

						//escape
						memcpy(cursor,esdelimiter,esdelimsize);cursor+=esdelimsize;
						//delim
						//split_add(&text,next,&cursor,&size);
						size-=next-text;text=next;

						//file
						next=(char*)memchr(text,a,size);
						split_add(&text,next,&cursor,&size);

						//ln_term
						memcpy(cursor,ln_term,ln_term_sz);cursor+=ln_term_sz;

						//content
						int f=files[explodes].file;
						lseek(f,0,(SEEK_SET));//was at size tell
						#pragma GCC diagnostic push
						#pragma GCC diagnostic ignored "-Wunused-result"
						read(f,cursor,files[explodes].size);//can close now but is extra code
						#pragma GCC diagnostic pop
						cursor+=files[explodes].size;
						explodes++;

						//escape
						memcpy(cursor,esdelimiter,esdelimsize);cursor+=esdelimsize;
						//delim
						next+=sdelimsize;
						//split_add(&text,next,&cursor,&size);
						size-=next-text;text=next;
					}while(true);
					memcpy(cursor,text,size);

					free(*p_text);
					*p_text=newtext;*p_size=calculated_new_size;
					filesfree(files);
					return true;
				}
				return false;
			}
		}
		return true;
	}
	return false;
}
void dir_prefix_free(){
	if(dir_prefix){free(dir_prefix);dir_prefix=nullptr;}
}
//wrapper: owns dir_prefix for the read -- sets it from argfile right before the read,
//frees it right after, on every exit path of split_grab_impl (success or failure).
bool split_grab(char**p_text,size_t*p_size,char*argfile){
	if(split_dir_prefix(argfile)){
		bool r=split_grab_impl(p_text,p_size);
		dir_prefix_free();
		return r;
	}
	return false;
}

void split_writeprefs(int f){//not bool because is last
	bar_byte sz=strlen(sdelimiter);
	if(write(f,&sz,extlen_size)==extlen_size){
		if(write(f,sdelimiter,sz)==sz){
			sz=strlen(esdelimiter);
			if(write(f,&sz,extlen_size)==extlen_size){
				if(write(f,esdelimiter,sz)==sz){
					sz=strlen(split_out);
					if(write(f,&sz,extlen_size)==extlen_size){
						if(write(f,split_out,sz)==sz){
							sz=strlen(split_extension);
							if(write(f,&sz,extlen_size)==extlen_size){
								if(write(f,split_extension,sz)==sz){
									sz=strlen(split_outext);
									if(write(f,&sz,extlen_size)==extlen_size){
										if(write(f,split_outext,sz)==sz){
											sz=strlen(split_outformatext);
											if(write(f,&sz,extlen_size)==extlen_size){
												if(write(f,split_outformatext,sz)==sz){
													sz=strlen(escape_delims);
													if(write(f,&sz,extlen_size)==extlen_size){
														if(write(f,escape_delims,sz)==sz){
															sz=strlen(split_frameext);
															if(write(f,&sz,extlen_size)==extlen_size){
																if(write(f,split_frameext,sz)==sz){
																	sz=strlen(split_dboardext);
																	if(write(f,&sz,extlen_size)==extlen_size){
																		#pragma GCC diagnostic push
																		#pragma GCC diagnostic ignored "-Wunused-result"
																		write(f,split_dboardext,sz);
																		#pragma GCC diagnostic pop
																	}
																}
															}
														}
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}
void split_readprefs(int f){//not bool because is last
	bar_byte len;
	if(read(f,&len,extlen_size)==extlen_size){
		sdelimiter_new=(char*)malloc(len+1);
		if(sdelimiter_new){//!=nullptr
			if(read(f,sdelimiter_new,len)==len){
				sdelimiter_new[len]='\0';
				sdelimiter=sdelimiter_new;
				if(read(f,&len,extlen_size)==extlen_size){
					esdelimiter_new=(char*)malloc(len+1);
					if(esdelimiter_new){//!=nullptr
						if(read(f,esdelimiter_new,len)==len){
							esdelimiter_new[len]='\0';
							esdelimiter=esdelimiter_new;
							if(read(f,&len,extlen_size)==extlen_size){
								split_out_new=(char*)malloc(len+1);
								if(split_out_new){//!=nullptr
									if(read(f,split_out_new,len)==len){
										split_out_new[len]='\0';
										split_out=split_out_new;
										if(read(f,&len,extlen_size)==extlen_size){
											split_extension_new=(char*)malloc(len+1);
											if(split_extension_new){//!=nullptr
												if(read(f,split_extension_new,len)==len){
													split_extension_new[len]='\0';
													split_extension=split_extension_new;
													if(read(f,&len,extlen_size)==extlen_size){
														split_outext_new=(char*)malloc(len+1);
														if(split_outext_new){//!=nullptr
															if(read(f,split_outext_new,len)==len){
																split_outext_new[len]='\0';
																split_outext=split_outext_new;
																if(read(f,&len,extlen_size)==extlen_size){
																	split_outformatext_new=(char*)malloc(len+1);
																	if(split_outformatext_new){//!=nullptr
																		if(read(f,split_outformatext_new,len)==len){
																			split_outformatext_new[len]='\0';
																			split_outformatext=split_outformatext_new;
																			if(read(f,&len,extlen_size)==extlen_size){
																				escape_delims_new=(char*)malloc(len+1);
																				if(escape_delims_new){//!=nullptr
																					if(read(f,escape_delims_new,len)==len){
																						escape_delims_new[len]='\0';
																						escape_delims=escape_delims_new;
																						if(read(f,&len,extlen_size)==extlen_size){
																							split_frameext_new=(char*)malloc(len+1);
																							if(split_frameext_new){//!=nullptr
																								if(read(f,split_frameext_new,len)==len){
																									split_frameext_new[len]='\0';
																									split_frameext=split_frameext_new;
																									if(read(f,&len,extlen_size)==extlen_size){
																										split_dboardext_new=(char*)malloc(len+1);
																										if(split_dboardext_new){//!=nullptr
																											if(read(f,split_dboardext_new,len)==len){
																												split_dboardext_new[len]='\0';
																												split_dboardext=split_dboardext_new;
																											}
																										}
																									}
																								}
																							}
																						}
																					}
																				}
																			}
																		}
																	}
																}
															}
														}
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
}
void split_freeprefs(){
	if(sdelimiter_new)free(sdelimiter_new);//!=nullptr
	if(esdelimiter_new)free(esdelimiter_new);//!=nullptr
	if(split_out_new)free(split_out_new);//!=nullptr
	if(split_extension_new)free(split_extension_new);//!=nullptr
	if(split_outext_new)free(split_outext_new);//!=nullptr
	if(split_outformatext_new)free(split_outformatext_new);//!=nullptr
	if(escape_delims_new)free(escape_delims_new);//!=nullptr
	if(split_frameext_new)free(split_frameext_new);//!=nullptr
	if(split_dboardext_new)free(split_dboardext_new);//!=nullptr
}

static bool ext_verify(char*remover,bar_byte outext_size,bar_byte outformatext_size,bar_byte dboardext_size,size_t*size,bool is_dash_frames){
	size_t comparator[]={outext_size,outformatext_size,dboardext_size,strlen(split_frameext)};//size_t from outext size part

	char*outext=split_outext;size_t sz=outext_size;//EX
	if(remover!=split_out_path3){//will remove
		size_t s=split_out_path1-remover;//.qw considering qw.
		sz+=s;//.qwEX considering qw.EX
		comparator[0]=sz;
		outext=(char*)malloc(sz+1);//+null
		if(!outext)return false;
		s--;// qw
		memcpy(outext,remover+1,s); //qw
		outext[s]='.';s++; //qw.
		memcpy(outext+s,split_outext,outext_size+1);//qw.EX\0
	}

	char*comparable[]={outext,split_outformatext,split_dboardext,split_frameext};

	char n=2;
	if(is_dash_frames){
		n+=2;
	}

	for(char i=0;i<n-1;i++){
		for(char j=i+1;j<n;j++){
			if(comparator[i]==comparator[j]){
				if(memcmp(comparable[i],comparable[j],comparator[i])==0){
					if(remover!=split_out_path3)free(outext);
					return false;
				}
			}
		}
	}
	if(remover!=split_out_path3)free(outext);

	comparator[0]=outext_size;
	bar_byte max=0;
	for(char i=0;i<n;i++){// not n-1 for .oacf to also S save
		if(comparator[i]>max)max=comparator[i];
	}
	*size+=1+max+1;//seems that is also working for 0
	//can calculate more to reduce in function of remover but then need to calculate back, so, the charge is too big
	return true;
}
//true at ok
bool split_write_init(char*orig_filename){
//this is not full, more cases at first init
	sdelimiter_size=strlen(sdelimiter);
	esdelimiter_size=strlen(esdelimiter);
	//unsigned char s2=strlen(esdelimiter);fulldelim_size=sdelimiter_size+s2;fulldelim=(char*)malloc(fulldelim_size);
	//if(fulldelim){//!=nullptr
	//	memcpy(fulldelim,esdelimiter,s2);memcpy(fulldelim+s2,sdelimiter,sdelimiter_size);

	if(split_reminder_c==split_yes_mix){
		split_out_dboardfile=-1;
		split_out_formatfile=-1;

		size_t ancestors_diff=split_out_path2-split_out_path4;//this appears when mix folder is below orig, ./q/a.oac but osrc is at ./osrc
		bool is_dash_frames=!is_extension_ok_strict(split_frameext,orig_filename)&&*split_frameext!='\0'&&*split_dboardext!='\0';
		if(ancestors_diff!=0&&is_dash_frames){
			free(split_out_alloc1);free(split_out_alloc2);
			//cannot puts and soft return in curses
			//Splits are activated with dashboard/frames and the split_out folder was found in an ancestor folder instead of next to the source file. This combination isn't supported: move the split_out folder next to the source file, or turn off the dashboard extensions.");
			return false;
		}

		split_out_path2=split_out_alloc1+(split_out_path2-split_out_alloc2);
		split_out_path4+=split_out_size1;
		do{
			*split_out_path4=path_separator;
			split_out_path2++;split_out_path4++;
			if(split_out_path2==split_out_path3)break;
			char*a=split_out_path2;
			do{a++;}while(*a!=path_separator);
			size_t sz=a-split_out_path2;
			memcpy(split_out_path4,split_out_path2,sz);
			split_out_path2+=sz;split_out_path4+=sz;
		}while(true);

		if(is_extension_ok_strict(split_frameext,orig_filename)/*true*/){
			split_out_path1-=1+strlen(split_frameext);
		}else if(*split_extension!='\0')//was a.oac/a.oac.oc, is a.oac/a.oc but this change is not because of this but because a.py.oac/a.py is better than changing outext to py
			split_out_path1-=1+strlen(split_extension);//errors if only .oac were tested
		//and also remove the next extension to not let oaas3 predefine for oc or py
		char*remover=split_out_path1;
		while(split_out_path3!=remover){
			remover--;
			if(*remover=='.')break;
		}

		size_t size=split_out_path1-split_out_path3;// +1 will be with the existent null
		bar_byte outext_size=strlen(split_outext);
		bar_byte outformatext_size=strlen(split_outformatext);
		bar_byte dboardext_size=strlen(split_dboardext);

		size_t sizeplusoutext=size;
		if(!ext_verify(remover,outext_size,outformatext_size,dboardext_size,&sizeplusoutext,is_dash_frames)){
			free(split_out_alloc1);free(split_out_alloc2);
			return false;
		}

		split_out_size2-=ancestors_diff;
		char*a=(char*)realloc(split_out_alloc2,split_out_size2+sizeplusoutext);
		if(a){//!=nullptr
			memcpy(a+split_out_size2,split_out_path3,size);
			char*b=a+split_out_size2+size;
			char*c=b;
			if(outext_size){//!=0
				*b='.';b++;
			}
			memcpy(b,split_outext,outext_size+1);//at "" is also good for null end char
			free(split_out_alloc1);
			split_out_file=open_or_new(a);
			if(split_out_file!=-1){
				last_split_end=nullptr;
				if(is_extension_ok_strict(split_frameext,orig_filename)/*true*/){
					free(a);
					return true;
				}
				if(remover!=split_out_path3)c-=split_out_path1-remover;
				if(outformatext_size){//!=0
					*c='.';c++;
				}
				memcpy(c,split_outformatext,outformatext_size+1);//format + null end
				split_out_formatfile=open_or_new(a);
				if(split_out_formatfile!=-1){
					if(is_dash_frames){//frameext is required, it's part of every entry's name
						memcpy(c,split_dboardext,dboardext_size+1);//same slot as split_outformatext above, reused
						split_out_dboardfile=open_or_new(a);
						if(split_out_dboardfile==-1){
							close(split_out_file);close(split_out_formatfile);
							free(a);
							return false;
						}
						dboard_dirs=nullptr;dboard_dirs_count=0;dboard_dirs_cap=0;

						//stash the split_out root folder path (a[0..split_out_size2), incl. trailing
						//path_separator) before 'a' gets reused/freed below: split_write_dboard needs
						//it for the whole write session to build per-directory .oacf file paths.
						split_out_root=a;
						split_out_root_len=split_out_size2;
						dboard_files=nullptr;
					}else free(a);
					return true;
				}
				close(split_out_file);
			}
			free(a);
			return false;
		}
		free(split_out_alloc1);free(split_out_alloc2);
		return false;
	}
	return true;
}
void split_write_free(){
	//free(fulldelim);
	if(split_reminder_c==split_yes_mix){
		close(split_out_file);
		if(split_out_formatfile!=-1)close(split_out_formatfile);
		if(split_out_dboardfile!=-1){
			close(split_out_dboardfile);
			if(dboard_dirs){
				for(size_t k=0;k<dboard_dirs_count;k++)free(dboard_dirs[k]);
				free(dboard_dirs);
			}
			if(dboard_files){
				for(size_t k=0;k<dboard_dirs_count;k++)close(dboard_files[k]);
				free(dboard_files);
			}
			free(split_out_root);
		}
	}
}

static char decide_escape(char*bigstart,char*smallstart,char*smallend){//for split_write_split swwrite row call(in loop and last)
	char s='\0';
	if(split_reminder_c==split_yes_mix){
		char*split_end=smallend+esdelimiter_size;
		if(bigstart!=smallstart){
			char a=smallstart[-1];
			if(strchr(escape_delims,a)){//!=nullptr
				s=a;
			}
		}else{
			if(last_split_end==smallstart)s=last_escape_char_store;
		}
		last_split_end=split_end;
		last_escape_char_store=s;
	}
	return s;
}
static swrite_char write_escaped(void*buf,row_dword size){
	if(last_escape_char!='\0'){
		row_dword start=0;
		char out1[2] = {'\\', '\\'};
		char out2[2] = {'\\', last_escape_char};
		for (row_dword i = 0; i < size; i++) {
			char c = ((char*)buf)[i];
			if ((c == '\\') || (c == last_escape_char)) {
				// write pending data
				if (i > start) {
					if (uni_write(split_out_file, (char*)buf + start, i - start) != (ssize_t)(i - start))
						return swrite_bad;
				}
				// choose which buffer to use
				char *out = (c == '\\') ? out1 : out2;
				// single write call
				if (write(split_out_file, out, 2) != 2)
					return swrite_bad;
				// update start
				start = i + sizeof(char);
			}
		}
		// write remaining tail
		if (start < size) {
			if (uni_write(split_out_file, (char*)buf + start, size - start) != (ssize_t)(size - start))
				return swrite_bad;
		}
		return swrite_ok;
	}
	return swrite_not;
}

swrite_char swrite(int f,void*buf,row_dword size){
	if((ssize_t)uni_write(f,buf,size)==size){  //ssize_t windows warning
		if(split_reminder_c==split_yes_mix){
			swrite_char c=write_escaped(buf,size);
			if(c==swrite_not){
				if((ssize_t)uni_write(split_out_file,buf,size)==size){  //ssize_t windows warning
					return swrite_ok;
				}
				return swrite_bad;
			}
			return c;
		}
		return swrite_ok;
	}
	return swrite_bad;
}
static swrite_char swwrite_if(int f,char*buf,row_dword size,row_dword off){
	if(off==0)return swwrite(f,buf,size);
	return swrite(f,buf,size);
}

//writes '|||dirname.oacf|||'+ln_term to split_out_dboardfile for file's parent directory
//(e.g. "orig/main/d.as" -> "main"), the first time that directory is seen for the file
//currently being split, opening that directory's own "dirname.oacf" content file at the
//same time. every call (first time or not) then appends this file's own entry to that
//directory's .oacf file, as '|||../file|||'+ln_term (the ".." undoes split_out being one folder
//down from the source file -- see at split error dboard ancestor for why that must hold)
//true if ok
static bool split_write_dboard(char*file){
	char*end=strrchr(file,path_separator);
	if(!end)return true;//no directory component, nothing to index
	char*start=end;
	while(start!=file&&*(start-1)!=path_separator)start--;
	size_t len=end-start;
	if(len==0)return true;

	size_t k;
	bool found=false;
	for(k=0;k<dboard_dirs_count;k++){
		if(strlen(dboard_dirs[k])==len&&memcmp(dboard_dirs[k],start,len)==0){found=true;break;}
	}

	size_t frameext_len=strlen(split_frameext);//guaranteed non-empty: split_out_dboardfile only opens when split_frameext is set too
	if(!found){
		if(dboard_dirs_count==dboard_dirs_cap){
			size_t newcap=dboard_dirs_cap?dboard_dirs_cap+8:8;//cannot think at overflow because there are many delimiters/modules/extensions involved
			char**p=(char**)realloc(dboard_dirs,sizeof(char*)*newcap);
			if(!p)return false;
			dboard_dirs=p;
			int*fp=(int*)realloc(dboard_files,sizeof(int)*newcap);
			if(!fp)return false;
			dboard_files=fp;
			dboard_dirs_cap=newcap;
		}
		char*copy=(char*)malloc(len+1);
		if(!copy)return false;
		memcpy(copy,start,len);copy[len]='\0';

		//"<split_out_root><dirname>.<frameext>" -- same folder as split_out_file/
		//split_out_formatfile/split_out_dboardfile
		char*oacfpath=(char*)malloc(split_out_root_len+len+1+frameext_len+1);
		if(!oacfpath){free(copy);return false;}
		memcpy(oacfpath,split_out_root,split_out_root_len);
		memcpy(oacfpath+split_out_root_len,start,len);
		oacfpath[split_out_root_len+len]='.';
		memcpy(oacfpath+split_out_root_len+len+1,split_frameext,frameext_len+1);//frameext+null
		int of=open_or_new(oacfpath);
		free(oacfpath);
		if(of==-1){free(copy);return false;}

		k=dboard_dirs_count;
		dboard_dirs[k]=copy;
		dboard_files[k]=of;
		dboard_dirs_count++;

		if(write(split_out_dboardfile,sdelimiter,sdelimiter_size)!=sdelimiter_size)return false;
		if((size_t)write(split_out_dboardfile,start,len)!=len)return false;
		char dot='.';if(write(split_out_dboardfile,&dot,1)!=1)return false;
		if((size_t)write(split_out_dboardfile,split_frameext,frameext_len)!=frameext_len)return false;
		if(write(split_out_dboardfile,sdelimiter,sdelimiter_size)!=sdelimiter_size)return false;
		if(write(split_out_dboardfile,ln_term,ln_term_sz)!=ln_term_sz)return false;
	}

	int of=dboard_files[k];
	if(write(of,sdelimiter,sdelimiter_size)!=sdelimiter_size)return false;
	char up[2]={'.','.'};if(write(of,up,2)!=2)return false;
	char sep=path_separator;if(write(of,&sep,1)!=1)return false;
	size_t filelen=strlen(file);
	if((size_t)write(of,file,filelen)!=filelen)return false;
	if(write(of,sdelimiter,sdelimiter_size)!=sdelimiter_size)return false;
	if(write(of,ln_term,ln_term_sz)!=ln_term_sz)return false;
	return true;
}
//true if ok
static bool split_write_split_base(char*file,char*path_name,size_t start,size_t end,row_dword size,bool*majorerror){
	if(split_reminder_c==split_yes_mix){
		if(split_out_formatfile!=-1){
			row_dword sz=strlen(file)+1;
			if((ssize_t)uni_write(split_out_formatfile,file,sz)!=sz){
				*majorerror=true;return false;
			}
		}
		if(split_out_dboardfile!=-1){
			if(!split_write_dboard(path_name)){
				*majorerror=true;return false;
			}
		}
	}
	char*path=resolve_path_with_prefix(path_name);
	int f=path?open_or_new(path):-1;
	if(dir_prefix&&path)free(path);
	if(f!=-1){
		for(size_t k=start;k<end;k++){
			row*r=&rows[k];
			row_dword sz=r->sz;
			if(swwrite(f,r->data,sz)==swrite_bad){close(f);*majorerror=true;return false;}
			if(swrite(f,ln_term,ln_term_sz)==swrite_bad){close(f);*majorerror=true;return false;}
		}
		row*r=&rows[end];
		if(swwrite(f,r->data,size)==swrite_ok){close(f);return true;}
		close(f);*majorerror=true;return false;
	}
	clue=start;*majorerror=false;return false;
}
static bool split_write_split(char*file,size_t start,size_t end,row_dword size,bool*majorerror){
	char*path_name=uni_decode_new(file);//the name is from the text
	if(path_name==nullptr){*majorerror=true;return false;}
	bool b=split_write_split_base(file,path_name,start,end,size,majorerror);
	free(path_name);
	return b;
}
static bool split_write_orig(int orig_file,char*cursor,unsigned int size,bool*majorerror){
	if(write(orig_file,sdelimiter,sdelimiter_size)==sdelimiter_size)
		if((ssize_t)uni_write(orig_file,cursor,size)==size)   //ssize_t windows warning
			if(write(orig_file,sdelimiter,sdelimiter_size)==sdelimiter_size)
				return true;
	*majorerror=true;return false;
}
//esdelimiter is a run of identical chars ("///"), so when real content ends in the
//same char (e.g. "*/" right before the closing "///"), memmem's leftmost match lands
//one (or more) chars too early: it eats into content that should stay literal and
//leaves the true last delimiter char behind to leak out as stray text. slide the match
//to the rightmost position that still matches, so any extra leading delimiter-char
//bytes fall back into content where they belong. ptr must already be a confirmed match.
//CLOSING match only: do NOT use this on the opening match. there the ambiguous extra
//slash(es) sit AFTER the delimiter (e.g. an absolute-path filename "///a/b/c"), so
//sliding right would wrongly eat the filename's leading '/' into the delimiter.
//also, (buf)+(bufsz) compare is justified because these lines are not with ->spc style, they are one after another
#define split_macro(ptr,buf,bufsz) while((ptr)+1+esdelimiter_size<=(buf)+(bufsz)&&memcmp((ptr)+1,esdelimiter,esdelimiter_size)==0)(ptr)++

//null or error
const char* split_write(size_t*_index,int orig_file,row_dword*_off,bool*majorerror){
	size_t i=*_index;
	row*rw=&rows[i];
	char*data=rw->data+*_off;
	unsigned int size=rw->sz-*_off;
	char*pointer=(char*)memmem(data,size,esdelimiter,esdelimiter_size);//fulldelim,fulldelim_size
	if(pointer){//!=nullptr
		char*cursor=pointer+esdelimiter_size;//fulldelim_size
		size-=cursor-data;
		if(size!=0){
			i++;
			for(size_t j=i;j<rows_tot;j++){
				rw=&rows[j];
				char*content=rw->data;
				unsigned int sz=rw->sz;
				char*marker=(char*)memmem(content,sz,esdelimiter,esdelimiter_size);//fulldelim,fulldelim_size
				if(marker){//!=nullptr
					split_macro(marker,content,sz);
					if(swwrite_if(orig_file,data,pointer-data,*_off)==swrite_ok){
						unsigned int part=marker-content;
						*_index=j;
						*_off=part+esdelimiter_size;

						//char aux=cursor[size];//also alloced rows have +1
						cursor[size]='\0';//this is for unmodified where ln_term is there, for alloced is undefined there
						//cursor[size]=aux;//is not important to have ln_term back there
						last_escape_char=decide_escape(data,pointer,marker);
						bool b=split_write_split(cursor,i,j,part,majorerror);
						last_escape_char='\0';//why? swrite is also at orig+mix, it must be cleared, and this is the only clear so error/no error and 1 clean
						if(b/*true*/){
							if(split_write_orig(orig_file,cursor,size,majorerror)/*true*/)return nullptr;
						}else if(*majorerror==false)split_write_orig(orig_file,cursor,size,majorerror);
					}else *majorerror=true;
					return "Error(s) at split write";
				}
			}
		}
	}
	return nullptr;
}

void split_inits_default(){
	splits_flag=false;
	sdelimiter_new=nullptr;
	esdelimiter_new=nullptr;
	split_out_new=nullptr;
	split_extension_new=nullptr;
	split_outext_new=nullptr;
	split_outformatext_new=nullptr;
	escape_delims_new=nullptr;
	last_escape_char='\0';
	split_frameext_new=nullptr;
	split_dboardext_new=nullptr;
}
void split_inits(){
	split_reminder_c=split_no;
	sdelimiter=(char*)"|||";// iso forbids
	esdelimiter=(char*)"///";
	split_out=(char*)"osrc";
	split_extension=(char*)"oac";
	split_outext=(char*)"";//was oc but the reason is at split_write_init at split_extension
	split_outformatext=(char*)"split";
	escape_delims=(char*)"\"'";
	split_frameext=(char*)"oacf";
	split_dboardext=(char*)"oacd";
}
