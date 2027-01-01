// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Independent, idlc-generated endpoint. No SMART headers or transport adapters.
#include <dds/dds.h>
#include <dds/ddsi/ddsi_serdata.h>
#include "Reading.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool failed(const char *operation, dds_return_t status)
{
    fprintf(stderr, "Cyclone %s: %s (%d)\n", operation, dds_strretcode(status), (int)status);
    return false;
}

static bool check_qos(dds_entity_t endpoint, dds_data_representation_id_t requested)
{
    dds_qos_t *actual = dds_create_qos();
    if (!actual) return false;
    dds_reliability_kind_t reliability;
    dds_durability_kind_t durability;
    dds_data_representation_id_t *ids = NULL;
    uint32_t n = 0;
    const bool ok = dds_get_qos(endpoint, actual) == DDS_RETCODE_OK &&
        dds_qget_reliability(actual, &reliability, NULL) && reliability == DDS_RELIABILITY_RELIABLE &&
        dds_qget_durability(actual, &durability) && durability == DDS_DURABILITY_VOLATILE &&
        dds_qget_data_representation(actual, &n, &ids) && n == 1 && ids && ids[0] == requested;
    if (ids) dds_free(ids);
    dds_delete_qos(actual);
    if (!ok) fputs("Cyclone endpoint QoS mismatch\n", stderr);
    return ok;
}

static bool wait_for_peer(dds_entity_t endpoint, bool writer)
{
    const dds_time_t end = ddsrt_time_monotonic().v + DDS_SECS(15);
    do {
        const dds_return_t count = writer ? dds_get_matched_subscriptions(endpoint, NULL, 0)
                                          : dds_get_matched_publications(endpoint, NULL, 0);
        if (count < 0) return failed("discovery", count);
        if (count == 1) return true;
        if (count > 1) {
            fputs("Cyclone expected exactly one matching peer\n", stderr);
            return false;
        }
        dds_sleepfor(DDS_MSECS(20));
    } while (ddsrt_time_monotonic().v < end);
    fputs("Cyclone discovery timeout\n", stderr);
    return false;
}

static bool send_reading(dds_entity_t writer)
{
    const R23Interop_Reading sample = {
        .serial_no = -73, .flags = 0x12345678u, .label = "DDS-XTypes"
    };
    // Allow the remote volatile reader to observe our announcement as well.
    dds_sleepfor(DDS_MSECS(500));
    dds_return_t rc = dds_write(writer, &sample);
    if (rc != DDS_RETCODE_OK) return failed("write", rc);
    rc = dds_wait_for_acks(writer, DDS_SECS(5));
    if (rc != DDS_RETCODE_OK) return failed("wait_for_acks", rc);
    return true;
}

static bool validate(const struct ddsi_serdata *data, int version)
{
    // Inspect the same sample that the generated descriptor decodes. Cyclone
    // can normalize the byte order, so allow both endiannesses of PLAIN_CDR.
    uint8_t header[4];
    if (ddsi_serdata_size(data) < sizeof(header)) return false;
    ddsi_serdata_to_ser(data, 0, sizeof(header), header);
    if (header[0] != 0 || (header[1] & 0xfeu) != (version == 1 ? 0u : 6u)) {
        fprintf(stderr, "Cyclone unexpected encapsulation %02x%02x\n",
                (unsigned)header[0], (unsigned)header[1]);
        return false;
    }
    // The idlc mapping of string<32> is a fixed char[33].
    R23Interop_Reading sample = {0};
    return ddsi_serdata_to_sample(data, &sample, NULL, NULL) &&
           sample.serial_no == -73 && sample.flags == 0x12345678u &&
           memcmp(sample.label, "DDS-XTypes", sizeof("DDS-XTypes")) == 0;
}

static bool receive_reading(dds_entity_t reader, int version)
{
    const dds_time_t end = ddsrt_time_monotonic().v + DDS_SECS(10);
    do {
        struct ddsi_serdata *data = NULL;
        dds_sample_info_t info;
        const dds_return_t rc = dds_takecdr(reader, &data, 1, &info, DDS_ANY_STATE);
        if (rc < 0) return failed("takecdr", rc);
        if (rc > 0) {
            const bool ok = data && info.valid_data && validate(data, version);
            if (data) ddsi_serdata_unref(data);
            if (!ok) fputs("Cyclone invalid sample, encoding or field values\n", stderr);
            return ok;
        }
        dds_sleepfor(DDS_MSECS(20));
    } while (ddsrt_time_monotonic().v < end);
    fputs("Cyclone sample timeout\n", stderr);
    return false;
}

static bool run(dds_entity_t participant, const char *name, bool writer, int version)
{
    const dds_data_representation_id_t rep = version == 1 ? DDS_DATA_REPRESENTATION_XCDR1
                                                          : DDS_DATA_REPRESENTATION_XCDR2;
    dds_qos_t *qos = dds_create_qos();
    if (!qos) return false;
    dds_qset_data_representation(qos, 1, &rep);
    dds_qset_reliability(qos, DDS_RELIABILITY_RELIABLE, DDS_SECS(3));
    dds_qset_durability(qos, DDS_DURABILITY_VOLATILE);
    const dds_entity_t topic = dds_create_topic(participant, &R23Interop_Reading_desc, name, qos, NULL);
    if (topic < 0) {
        dds_delete_qos(qos);
        return failed("create_topic", topic);
    }
    const dds_entity_t endpoint = writer ? dds_create_writer(participant, topic, qos, NULL)
                                         : dds_create_reader(participant, topic, qos, NULL);
    dds_delete_qos(qos);
    if (endpoint < 0) return failed("create_endpoint", endpoint);
    if (!check_qos(endpoint, rep) || !wait_for_peer(endpoint, writer)) return false;
    if (getenv("B31_TRACE")) {
        fprintf(stderr, "ns=%lld event=%s_matched\n", (long long)dds_time(),writer?"writer":"reader");
        const char *ready = getenv("B31_READER_READY");
        if (!writer && ready) {
            FILE *marker = fopen(ready, "wx");
            if (!marker || fclose(marker) != 0) return false;
        }
    }
    return writer ? send_reading(endpoint) : receive_reading(endpoint, version);
}

int main(int argc, char **argv)
{
    if (argc != 5 || (strcmp(argv[1], "writer") && strcmp(argv[1], "reader")) ||
        (strcmp(argv[2], "1") && strcmp(argv[2], "2")) || !*argv[3] || !*argv[4]) {
        fputs("Usage: live_cyclone writer|reader 1|2 domain topic\n", stderr);
        return 2;
    }
    char *end = NULL;
    const long domain = strtol(argv[3], &end, 10);
    if (*end || domain < 0 || domain > 232) return 2;
    const bool writer = strcmp(argv[1], "writer") == 0;
    const int version = argv[2][0] - '0';
    const dds_entity_t participant = dds_create_participant((dds_domainid_t)domain, NULL, NULL);
    if (participant < 0) {
        failed("create_participant", participant);
        return 1;
    }
    const bool ok = run(participant, argv[4], writer, version);
    if (ok) dds_sleepfor(DDS_MSECS(500)); // Keep the endpoint alive for the peer's ACK exchange.
    const dds_return_t rc = dds_delete(participant);
    if (rc != DDS_RETCODE_OK) failed("delete", rc);
    if (!ok || rc != DDS_RETCODE_OK) return 1;
    printf("peer=cyclone role=%s xcdr=%d matched=1 serial_no=-73 flags=0x12345678 label=DDS-XTypes verified=1\n",
           argv[1], version);
    return 0;
}
