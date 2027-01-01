// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
#include <dds/dds.h>
#include <dds/cdr/dds_cdrstream.h>
#include "Telemetry.h"
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>

// The generated and runtime descriptors share the same native FINAL layout.
// Never pass a C++ object with an assumed layout to the C stream reader.
static const dds_cdrstream_allocator_t alloc = {malloc, realloc, free};
static dds_entity_t participant;
static dds_topic_descriptor_t *runtime;
static dds_ostream_t writer;

// Obtain the runtime descriptor from the exact idlc TypeInformation.
// Registration and lookup are outside the timed region.
static bool runtime_from_idl(const dds_topic_descriptor_t *schema,dds_topic_descriptor_t **out)
{
    dds_entity_t topic=dds_create_topic(participant,schema,"BenchSchemaSource",NULL,NULL);
    if (topic<0) return false;
    dds_typeinfo_t *info=NULL;
    bool ok=dds_get_typeinfo(topic,&info)==DDS_RETCODE_OK &&
        dds_create_topic_descriptor(DDS_FIND_SCOPE_LOCAL_DOMAIN,participant,info,0,out)==DDS_RETCODE_OK;
    if (info) dds_free_typeinfo(info);
    dds_delete(topic);
    return ok;
}

bool bench_cyclone_open(void)
{
    participant = dds_create_participant(DDS_DOMAIN_DEFAULT, NULL, NULL);
    if (participant < 0 || !runtime_from_idl(&Bench_Telemetry_desc,&runtime) ||
        runtime->m_size != sizeof(Bench_Telemetry)) return false;
    // Three primitive ADR instructions, each followed by the sample field offset.
    const uint32_t *ops = runtime->m_ops;
    return ops[1] == offsetof(Bench_Telemetry,id) && ops[3] == offsetof(Bench_Telemetry,ticks) &&
           ops[5] == offsetof(Bench_Telemetry,active);
}

const unsigned char *bench_write(const dds_topic_descriptor_t *,uint32_t,const void *,uint32_t);
bool bench_read(const dds_topic_descriptor_t *,uint32_t,void *);
static dds_topic_descriptor_t *record;

const dds_topic_descriptor_t *bench_record_descriptor(void) { return record; }

bool bench_record_open(const dds_topic_descriptor_t *schema,unsigned count)
{
    if (!count || count > 128) return false;
    if (record) dds_delete_topic_descriptor(record);
    record = NULL;
    if (!runtime_from_idl(schema,&record) || record->m_size != count*sizeof(int32_t)) return false;
    for (unsigned j=0; j<count; ++j)
        if (record->m_ops[2*j+1] != j*sizeof(int32_t)) return false;
    return true;
}

void bench_cyclone_close(void)
{
    if (record) dds_delete_topic_descriptor(record);
    if (writer.m_buffer) dds_ostream_fini(&writer,&alloc);
    if (runtime) dds_delete_topic_descriptor(runtime);
    if (participant > 0) dds_delete(participant);
}

const unsigned char *bench_cyclone_encode(bool dynamic, uint32_t version, const Bench_Telemetry *sample, uint32_t expected)
{
    return bench_write(dynamic ? runtime : &Bench_Telemetry_desc,version,sample,expected);
}

const unsigned char *bench_write(const dds_topic_descriptor_t *desc,uint32_t version,const void *sample,uint32_t expected)
{
    dds_ostream_t next;
    dds_ostream_init(&next,&alloc,expected,version);
    if (!dds_stream_write(&next,&alloc,(const char *)sample,desc->m_ops) || next.m_index != expected) {
        fprintf(stderr,"write XCDR%u expected=%u actual=%u\n",version,expected,next.m_index);
        dds_ostream_fini(&next,&alloc);
        return NULL;
    }
    if (writer.m_buffer) dds_ostream_fini(&writer,&alloc);
    writer = next;
    return writer.m_buffer;
}

// Immediately follows a successful write of the same sample and representation.
const unsigned char *bench_rewrite(const dds_topic_descriptor_t *desc,const void *sample,uint32_t expected)
{
    writer.m_index=0;
    if (!dds_stream_write(&writer,&alloc,(const char *)sample,desc->m_ops) ||
        writer.m_index!=expected) return NULL;
    return writer.m_buffer;
}

bool bench_cyclone_decode(bool dynamic, uint32_t version, Bench_Telemetry *out)
{
    // Only this process's own checked, little-endian, fixed-layout payloads.
    return bench_read(dynamic ? runtime : &Bench_Telemetry_desc,version,out);
}

bool bench_read(const dds_topic_descriptor_t *desc,uint32_t version,void *out)
{
    dds_istream_t reader;
    dds_istream_init(&reader,writer.m_index,writer.m_buffer,version);
    bool ok = dds_stream_read(&reader,(char *)out,&alloc,desc->m_ops) != NULL &&
              reader.m_index == writer.m_index;
    if (!ok) fprintf(stderr,"read XCDR%u expected=%u actual=%u\n",version,writer.m_index,reader.m_index);
    dds_istream_fini(&reader);
    return ok;
}

void bench_track_fini(Bench_TrackData *sample)
{
    dds_stream_free_sample(sample,&alloc,Bench_TrackData_desc.m_ops);
}
