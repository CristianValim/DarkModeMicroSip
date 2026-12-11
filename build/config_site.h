/* pjproject config_site.h used to build MicroSIP (without video).
 * Features chosen to match the official MicroSIP: TLS/SRTP/DTLS via OpenSSL,
 * opus, G.729 (bcg729), G.722, G.722.1, GSM, iLBC and Speex codecs, WebRTC echo canceller.
 */
#define PJMEDIA_HAS_VIDEO               0

#define PJ_HAS_SSL_SOCK                 1
#define PJ_SSL_SOCK_IMP                 PJ_SSL_SOCK_IMP_OPENSSL
#define PJMEDIA_HAS_SRTP                1
#define PJMEDIA_SRTP_HAS_DTLS           1

#define PJMEDIA_HAS_OPUS_CODEC          1
#define PJMEDIA_HAS_BCG729              1
#define PJMEDIA_HAS_G722_CODEC          1
#define PJMEDIA_HAS_G7221_CODEC         1
#define PJMEDIA_HAS_GSM_CODEC           1
#define PJMEDIA_HAS_ILBC_CODEC          1
#define PJMEDIA_HAS_SPEEX_CODEC         1

#define PJMEDIA_HAS_WEBRTC_AEC          1

#define PJSUA_MAX_CALLS                 32
#define PJSUA_MAX_ACC                   32

/* bcg729 linked statically (no __declspec(dllimport)) */
#define BCG729_STATIC                   1
