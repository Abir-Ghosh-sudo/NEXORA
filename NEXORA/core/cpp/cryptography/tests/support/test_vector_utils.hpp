#pragma once
#include <openssl/evp.h>
#include <stdexcept>
#include <string>
#include <vector>
namespace nexora::test {
inline std::vector<unsigned char> decodeHex(const std::string& input) {
    if (input.size() % 2U != 0U) throw std::runtime_error("hex input has odd length");
    const auto digit=[](char value)->unsigned char {
        if(value>='0'&&value<='9') return static_cast<unsigned char>(value-'0');
        if(value>='A'&&value<='F') return static_cast<unsigned char>(value-'A'+10);
        if(value>='a'&&value<='f') return static_cast<unsigned char>(value-'a'+10);
        throw std::runtime_error("hex input contains a non-hexadecimal character");
    };
    std::vector<unsigned char> output;
    output.reserve(input.size()/2U);
    for(std::size_t i=0;i<input.size();i+=2U)
        output.push_back(static_cast<unsigned char>((digit(input[i])<<4U)|digit(input[i+1U])));
    return output;
}
inline std::vector<unsigned char> exportOctetParam(
    EVP_PKEY* key,const char* name,std::size_t maximumSize) {
    std::vector<unsigned char> output(maximumSize);
    std::size_t actualSize=0;
    if(EVP_PKEY_get_octet_string_param(key,name,output.data(),output.size(),&actualSize)!=1)
        throw std::runtime_error("OpenSSL key parameter export failed");
    if(actualSize>output.size()) throw std::runtime_error("OpenSSL returned an oversized key parameter");
    output.resize(actualSize);
    return output;
}
} // namespace nexora::test
