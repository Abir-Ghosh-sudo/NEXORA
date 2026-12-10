#include <nexora/cryptography/openssl_signature.hpp>
#include <openssl/err.h>
#include <memory>
#include <utility>
namespace nexora::security::cryptography {
namespace {
runtime::Error signatureError() {
 ERR_clear_error();
 return runtime::makeError(runtime::ErrorCode::SecurityViolation,
  runtime::ErrorCategory::Security,runtime::ErrorSeverity::Error,
  "OpenSSL ML-DSA-65 operation failed.");
}
}
runtime::Result<MlDsaKeyPair> OpenSslSignature::generateMlDsa65() {
 EVP_PKEY_CTX* raw=EVP_PKEY_CTX_new_from_name(nullptr,"ML-DSA-65",nullptr);
 if(!raw) return runtime::Result<MlDsaKeyPair>::failure(signatureError());
 std::unique_ptr<EVP_PKEY_CTX,decltype(&EVP_PKEY_CTX_free)> ctx(raw,EVP_PKEY_CTX_free);
 EVP_PKEY* key=nullptr;
 if(EVP_PKEY_keygen_init(ctx.get())<=0 || EVP_PKEY_generate(ctx.get(),&key)<=0 || !key)
  return runtime::Result<MlDsaKeyPair>::failure(signatureError());
 return runtime::Result<MlDsaKeyPair>::success(MlDsaKeyPair{
  OpenSslPKey(key,[](EVP_PKEY* p){EVP_PKEY_free(p);})});
}
runtime::Result<std::vector<std::uint8_t>> OpenSslSignature::signMlDsa65(
 const OpenSslPKey& key,const std::vector<std::uint8_t>& message) {
 if(!key || message.empty() || message.size()>16U*1024U*1024U)
  return runtime::Result<std::vector<std::uint8_t>>::failure(signatureError());
 EVP_MD_CTX* raw=EVP_MD_CTX_new();
 if(!raw) return runtime::Result<std::vector<std::uint8_t>>::failure(signatureError());
 std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(raw,EVP_MD_CTX_free);
 if(EVP_DigestSignInit(ctx.get(),nullptr,nullptr,nullptr,key.get())<=0)
  return runtime::Result<std::vector<std::uint8_t>>::failure(signatureError());
 std::size_t size=0;
 if(EVP_DigestSign(ctx.get(),nullptr,&size,message.data(),message.size())<=0 ||
    size==0U || size>1024U*1024U)
  return runtime::Result<std::vector<std::uint8_t>>::failure(signatureError());
 std::vector<std::uint8_t> signature(size);
 if(EVP_DigestSign(ctx.get(),signature.data(),&size,message.data(),message.size())<=0)
  return runtime::Result<std::vector<std::uint8_t>>::failure(signatureError());
 signature.resize(size);
 return runtime::Result<std::vector<std::uint8_t>>::success(std::move(signature));
}
runtime::Result<bool> OpenSslSignature::verifyMlDsa65(
 const OpenSslPKey& key,const std::vector<std::uint8_t>& message,
 const std::vector<std::uint8_t>& signature) {
 if(!key || message.empty() || signature.empty() ||
    message.size()>16U*1024U*1024U || signature.size()>1024U*1024U)
  return runtime::Result<bool>::failure(signatureError());
 EVP_MD_CTX* raw=EVP_MD_CTX_new();
 if(!raw) return runtime::Result<bool>::failure(signatureError());
 std::unique_ptr<EVP_MD_CTX,decltype(&EVP_MD_CTX_free)> ctx(raw,EVP_MD_CTX_free);
 if(EVP_DigestVerifyInit(ctx.get(),nullptr,nullptr,nullptr,key.get())<=0)
  return runtime::Result<bool>::failure(signatureError());
 const int verified=EVP_DigestVerify(ctx.get(),signature.data(),signature.size(),
    message.data(),message.size());
 if(verified==1) return runtime::Result<bool>::success(true);
 if(verified==0) { ERR_clear_error(); return runtime::Result<bool>::success(false); }
 return runtime::Result<bool>::failure(signatureError());
}
} // namespace nexora::security::cryptography
