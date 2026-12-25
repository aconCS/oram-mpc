#pragma once
#include <emp-sh2pc/emp-sh2pc.h>
using namespace emp; //this so we don't need :: before each thing we call from there, but then we need to call std:: before usual things...


//all this some stuff needed for eviction etc., you just put it as include when you write files
//this is for the secret parts that depend on connection and secret nums etc., like eviction for instance

using Context = SH2PCSession::ctx_t; //this like the connection context? it's like all the gates & wires the oram works on etc
using SignedInteger = Int_T<Context, 8>; 
using SecretBit = Bit_T<Context>; //essentially used like secret boolean T or F (it's a 0 or 1)
using UnsignedInteger = UInt_T<Context, 32>;

