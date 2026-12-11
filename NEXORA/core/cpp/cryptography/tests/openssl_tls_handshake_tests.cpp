#include <nexora/cryptography/openssl_tls.hpp>
#include <nexora/cryptography/openssl_signature.hpp>
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/x509.h>
#include <cassert>
#include <iostream>
#include <memory>
#include <string>
namespace {
using PKey=std::unique_ptr<EVP_PKEY,decltype(&EVP_PKEY_free)>;
using X509Ptr=std::unique_ptr<X509,decltype(&X509_free)>;
using Ctx=std::unique_ptr<SSL_CTX,decltype(&SSL_CTX_free)>;
using Ssl=std::unique_ptr<SSL,decltype(&SSL_free)>;
PKey makeServerKey() {
 EVP_PKEY_CTX* raw=EVP_PKEY_CTX_new_id(EVP_PKEY_RSA,nullptr); assert(raw);
 std::unique_ptr<EVP_PKEY_CTX,decltype(&EVP_PKEY_CTX_free)> ctx(raw,EVP_PKEY_CTX_free);
 assert(EVP_PKEY_keygen_init(ctx.get())>0);
 assert(EVP_PKEY_CTX_set_rsa_keygen_bits(ctx.get(),2048)>0);
 EVP_PKEY* key=nullptr; assert(EVP_PKEY_keygen(ctx.get(),&key)>0);
 return PKey(key,EVP_PKEY_free);
}
X509Ptr makeCertificate(EVP_PKEY* key,const EVP_MD* digest=EVP_sha256()) {
 X509* cert=X509_new(); assert(cert);
 assert(X509_set_version(cert,2)==1);
 assert(ASN1_INTEGER_set(X509_get_serialNumber(cert),1)==1);
 assert(X509_gmtime_adj(X509_getm_notBefore(cert),0)!=nullptr);
 assert(X509_gmtime_adj(X509_getm_notAfter(cert),3600)!=nullptr);
 assert(X509_set_pubkey(cert,key)==1);
 X509_NAME* name=X509_get_subject_name(cert); assert(name);
 const unsigned char cn[]="nexora-pqc-test";
 assert(X509_NAME_add_entry_by_txt(name,"CN",MBSTRING_ASC,cn,-1,-1,0)==1);
 assert(X509_set_issuer_name(cert,name)==1);
 assert(X509_sign(cert,key,digest)>0);
 return X509Ptr(cert,X509_free);
}
void installIdentity(SSL_CTX* server,SSL_CTX* trustedClient) {
 auto key=makeServerKey(); auto cert=makeCertificate(key.get());
 assert(SSL_CTX_use_certificate(server,cert.get())==1);
 assert(SSL_CTX_use_PrivateKey(server,key.get())==1);
 assert(SSL_CTX_check_private_key(server)==1);
 // The test client explicitly trusts this test-only self-signed identity.
 assert(X509_STORE_add_cert(SSL_CTX_get_cert_store(trustedClient),cert.get())==1);
}
void installMlDsaIdentity(SSL_CTX* server,SSL_CTX* trustedClient) {
 auto keys=nexora::security::cryptography::OpenSslSignature::generateMlDsa65();
 assert(keys.hasValue());
 auto cert=makeCertificate(keys.value().privateKey.get(),nullptr);
 assert(SSL_CTX_use_certificate(server,cert.get())==1);
 assert(SSL_CTX_use_PrivateKey(server,keys.value().privateKey.get())==1);
 assert(SSL_CTX_check_private_key(server)==1);
 assert(X509_STORE_add_cert(SSL_CTX_get_cert_store(trustedClient),cert.get())==1);
}
bool handshake(SSL_CTX* clientCtx,SSL_CTX* serverCtx,SSL** clientOut=nullptr,
 const char* hostname="nexora-pqc-test") {
 SSL* client=SSL_new(clientCtx); SSL* server=SSL_new(serverCtx); assert(client&&server);
 assert(SSL_set1_host(client,hostname)==1);
 BIO* clientBio=nullptr; BIO* serverBio=nullptr;
 assert(BIO_new_bio_pair(&clientBio,0,&serverBio,0)==1);
 SSL_set_bio(client,clientBio,clientBio); SSL_set_bio(server,serverBio,serverBio);
 SSL_set_connect_state(client); SSL_set_accept_state(server);
 bool clientDone=false,serverDone=false,failed=false;
 for(int i=0;i<1000 && !(clientDone&&serverDone);++i) {
  if(!clientDone) { const int rc=SSL_do_handshake(client); if(rc==1) clientDone=true;
   else { const int err=SSL_get_error(client,rc); if(err!=SSL_ERROR_WANT_READ&&err!=SSL_ERROR_WANT_WRITE) failed=true; } }
  if(!failed&&!serverDone) { const int rc=SSL_do_handshake(server); if(rc==1) serverDone=true;
   else { const int err=SSL_get_error(server,rc); if(err!=SSL_ERROR_WANT_READ&&err!=SSL_ERROR_WANT_WRITE) failed=true; } }
  if(failed) break;
 }
 const bool success=clientDone&&serverDone&&!failed;
 if(clientOut&&success) *clientOut=client; else SSL_free(client);
 SSL_free(server); return success;
}
}
int main() {
 using nexora::security::cryptography::OpenSslTls;
 Ctx server(SSL_CTX_new(TLS_server_method()),SSL_CTX_free);
 Ctx client(SSL_CTX_new(TLS_client_method()),SSL_CTX_free); assert(server&&client);
 installIdentity(server.get(),client.get());
 SSL_CTX_set_verify(client.get(),SSL_VERIFY_PEER,nullptr);
 assert(OpenSslTls::requireHybridTls13(server.get()).hasValue());
 assert(OpenSslTls::requireHybridTls13(client.get()).hasValue());
 SSL* completed=nullptr; assert(handshake(client.get(),server.get(),&completed));
 Ssl established(completed,SSL_free);
 assert(SSL_version(established.get())==TLS1_3_VERSION);
 assert(SSL_get_verify_result(established.get())==X509_V_OK);
 const char* group=SSL_get0_group_name(established.get());
 assert(group!=nullptr && std::string(group)=="X25519MLKEM768");
 // A trusted certificate with the wrong hostname must fail verification.
 assert(!handshake(client.get(),server.get(),nullptr,"wrong.nexora.test"));

 // An untrusted server certificate must fail verification.
 Ctx untrustedClient(SSL_CTX_new(TLS_client_method()),SSL_CTX_free);
 assert(untrustedClient);
 SSL_CTX_set_verify(untrustedClient.get(),SSL_VERIFY_PEER,nullptr);
 assert(!handshake(untrustedClient.get(),server.get()));

 Ctx classicalClient(SSL_CTX_new(TLS_client_method()),SSL_CTX_free); assert(classicalClient);
 SSL_CTX_set_verify(classicalClient.get(),SSL_VERIFY_NONE,nullptr);
 assert(SSL_CTX_set_min_proto_version(classicalClient.get(),TLS1_3_VERSION)==1);
 assert(SSL_CTX_set_max_proto_version(classicalClient.get(),TLS1_3_VERSION)==1);
 assert(SSL_CTX_set1_groups_list(classicalClient.get(),"X25519")==1);
 assert(!handshake(classicalClient.get(),server.get()));

 // A TLS 1.2-only peer must not trigger a protocol-version fallback.
 Ctx legacyClient(SSL_CTX_new(TLS_client_method()),SSL_CTX_free);
 assert(legacyClient);
 SSL_CTX_set_verify(legacyClient.get(),SSL_VERIFY_NONE,nullptr);
 assert(SSL_CTX_set_min_proto_version(legacyClient.get(),TLS1_2_VERSION)==1);
 assert(SSL_CTX_set_max_proto_version(legacyClient.get(),TLS1_2_VERSION)==1);
 assert(!handshake(legacyClient.get(),server.get()));
 // Exercise post-quantum authentication as well as hybrid key establishment.
 Ctx mlDsaServer(SSL_CTX_new(TLS_server_method()),SSL_CTX_free);
 Ctx mlDsaClient(SSL_CTX_new(TLS_client_method()),SSL_CTX_free);
 assert(mlDsaServer&&mlDsaClient);
 installMlDsaIdentity(mlDsaServer.get(),mlDsaClient.get());
 assert(SSL_CTX_set1_sigalgs_list(mlDsaServer.get(),"mldsa65")==1);
 assert(SSL_CTX_set1_sigalgs_list(mlDsaClient.get(),"mldsa65")==1);
 SSL_CTX_set_verify(mlDsaClient.get(),SSL_VERIFY_PEER,nullptr);
 assert(OpenSslTls::requireHybridTls13(mlDsaServer.get()).hasValue());
 assert(OpenSslTls::requireHybridTls13(mlDsaClient.get()).hasValue());
 SSL* mlDsaCompleted=nullptr;
 assert(handshake(mlDsaClient.get(),mlDsaServer.get(),&mlDsaCompleted));
 Ssl mlDsaEstablished(mlDsaCompleted,SSL_free);
 assert(SSL_get_verify_result(mlDsaEstablished.get())==X509_V_OK);
 assert(SSL_version(mlDsaEstablished.get())==TLS1_3_VERSION);
 const char* mlDsaGroup=SSL_get0_group_name(mlDsaEstablished.get());
 assert(mlDsaGroup!=nullptr && std::string(mlDsaGroup)=="X25519MLKEM768");
 X509* peerCertificate=SSL_get0_peer_certificate(mlDsaEstablished.get());
 assert(peerCertificate!=nullptr);
 EVP_PKEY* peerPublicKey=X509_get_pubkey(peerCertificate);
 assert(peerPublicKey!=nullptr);
 assert(EVP_PKEY_is_a(peerPublicKey,"ML-DSA-65")==1);
 EVP_PKEY_free(peerPublicKey);

 // A classical-signature-only client cannot authenticate to an ML-DSA-only server.
 Ctx classicalSignatureClient(SSL_CTX_new(TLS_client_method()),SSL_CTX_free);
 assert(classicalSignatureClient);
 assert(X509_STORE_add_cert(SSL_CTX_get_cert_store(classicalSignatureClient.get()),
  SSL_CTX_get0_certificate(mlDsaServer.get()))==1);
 SSL_CTX_set_verify(classicalSignatureClient.get(),SSL_VERIFY_PEER,nullptr);
 assert(SSL_CTX_set1_sigalgs_list(classicalSignatureClient.get(),
  "rsa_pss_rsae_sha256")==1);
 assert(OpenSslTls::requireHybridTls13(classicalSignatureClient.get()).hasValue());
 assert(!handshake(classicalSignatureClient.get(),mlDsaServer.get()));

 std::cout<<"Hybrid ML-KEM TLS 1.3, ML-DSA authentication, certificate validation and downgrade rejection passed.\\n";
}
