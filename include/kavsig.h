#ifndef KAVSIG_H
#define KAVSIG_H

#define KAV_VERSION "0.2612"

#define KAV_SIGNATURE_NAME_SIZE 32U
#define KAV_SIGNATURE_SIZE 64U

typedef struct KavSignature {
    char name[KAV_SIGNATURE_NAME_SIZE];
    unsigned char bytes[KAV_SIGNATURE_SIZE];
    unsigned int length;
} KavSignature;

int kav_parse_signature(const char *line, KavSignature *signature);
void kav_build_prefix(const KavSignature *signature, unsigned int *prefix);
int kav_match_chunk(const KavSignature *signature,
                    const unsigned int *prefix, unsigned int *matched,
                    const unsigned char *chunk, unsigned int chunk_length);

#endif
