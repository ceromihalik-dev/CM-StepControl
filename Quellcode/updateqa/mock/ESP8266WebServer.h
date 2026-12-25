#pragma once
#include <Arduino.h>
enum HTTPUploadStatus {UPLOAD_FILE_START, UPLOAD_FILE_WRITE, UPLOAD_FILE_END, UPLOAD_FILE_ABORTED};
struct Filename:std::string{
 using std::string::operator=;
 bool endsWith(const char* x)const{return size()>=strlen(x)&&compare(size()-strlen(x),strlen(x),x)==0;}
};
struct HTTPUpload{
 HTTPUploadStatus status=UPLOAD_FILE_START;
 Filename filename;
 std::string name="firmware";
 size_t totalSize=0,currentSize=0,contentLength=0;
 uint8_t buf[2048]{};
};
