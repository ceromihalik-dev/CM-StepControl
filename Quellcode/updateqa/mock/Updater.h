#pragma once
#include <Arduino.h>
#include <cassert>
#include <vector>
constexpr int U_FLASH=0;
struct UpdateMock{
 bool active=false,failStart=false,failEnd=false;
 int commits=0,attempts=0,discarded=0;
 size_t size=0,limit=0xffffffff;
 std::vector<uint8_t> body;
 bool isRunning(){return active;}
 bool begin(size_t n,int kind){
  assert(kind==U_FLASH);
  attempts++;
  if(active||failStart)return false;
  active=true;size=n;body.clear();return true;
 }
 size_t write(uint8_t* src,size_t n){
  assert(active&&n>0);
  assert(body.size()+n<=size);
  if(body.size()+n>limit)return 0;
  body.insert(body.end(),src,src+n);
  return n;
 }
 bool end(bool partial=false){
  assert(!partial&&active);
  active=false;
  if(body.size()!=size||failEnd){++discarded;return false;}
  ++commits;return true;
 }
};
inline UpdateMock Update;
