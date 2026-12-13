// Public key used to verify signed OTA firmware (see .github/workflows/release.yml).
// Generated from keys/public.key - the matching private key must stay secret.
#pragma once
#include <pgmspace.h>
static const char NAM_FW_SIGNING_PUBKEY[] PROGMEM = R"EOF(
-----BEGIN PUBLIC KEY-----
MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAvrxne+00aH5lfdI3D0vx
FmbLEuk9LrooFsPUXJPPnuRMbGsChwBDkfiXzMWhsmrLs//98wkMmSBzX+xGbBzD
hZD6OFXvIgfx62vzXr+Z+s44hQmqMb4xKUZVD0xaAtWkY6cU/4+zpO8QWDAE/wjF
VtR5IeVGebx7Km41f4tcINM0lhdL0Ls0eIa+L13jB4oeDcp07mzGX2fdsjzlZc7a
aBYrEGeeOx/2/sGSpcyCFY1jlhKrw+w3+wHZBbQnxaJizwTS0fjoE2YPZyacxFsk
ubsQKvWOrrdnS5ysGXwOhdB1ny8fnVlugy1Mq7ohS+EAOy/+eTR6kJs3UC/LlI4A
wQIDAQAB
-----END PUBLIC KEY-----
)EOF";
