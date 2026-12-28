#include <dds/dds.h>
#include <dds/cdr/dds_cdrstream.h>
#include "Telemetry.h"
#include <stdlib.h>
#include <stddef.h>

// The generated and runtime descriptors share the same native FINAL layout.
// Never pass a C++ object with an assumed layout to the C stream reader.
static const dds_cdrstream_allocator_t alloc = {malloc, realloc, free};
static dds_entity_t participant;
static dds_topic_descriptor_t *runtime;
static dds_ostream_t writer;

bool bench_cyclone_open(void)
{
    participant = dds_create_participant(DDS_DOMAIN_DEFAULT, NULL, NULL);
    if (participant < 0) return false;
    dds_dynamic_type_t type = dds_dynamic_type_create(participant,
        (dds_dynamic_type_descriptor_t){.kind=DDS_DYNAMIC_STRUCTURE, .name="RuntimeTelemetry"});
    if (type.ret != DDS_RETCODE_OK) return false;
    dds_typeinfo_t *info = NULL;
    bool ok = dds_dynamic_type_set_extensibility(&type, DDS_DYNAMIC_TYPE_EXT_FINAL) == DDS_RETCODE_OK &&
        dds_dynamic_type_add_member(&type, DDS_DYNAMIC_MEMBER_ID_PRIM(DDS_DYNAMIC_INT32,"id",1)) == DDS_RETCODE_OK &&
        dds_dynamic_type_add_member(&type, DDS_DYNAMIC_MEMBER_ID_PRIM(DDS_DYNAMIC_INT64,"ticks",2)) == DDS_RETCODE_OK &&
        dds_dynamic_type_add_member(&type, DDS_DYNAMIC_MEMBER_ID_PRIM(DDS_DYNAMIC_BOOLEAN,"active",3)) == DDS_RETCODE_OK &&
        dds_dynamic_type_register(&type, &info) == DDS_RETCODE_OK &&
        dds_create_topic_descriptor(DDS_FIND_SCOPE_LOCAL_DOMAIN,participant,info,0,&runtime) == DDS_RETCODE_OK;
    if (info) dds_free_typeinfo(info);
    dds_dynamic_type_unref(&type);
    if (!ok || runtime->m_size != sizeof(Bench_Telemetry)) return false;
    // Three primitive ADR instructions, each followed by the sample field offset.
    const uint32_t *ops = runtime->m_ops;
    return ops[1] == offsetof(Bench_Telemetry,id) && ops[3] == offsetof(Bench_Telemetry,ticks) &&
           ops[5] == offsetof(Bench_Telemetry,active);
}

void bench_cyclone_close(void)
{
    if (writer.m_buffer) dds_ostream_fini(&writer,&alloc);
    if (runtime) dds_delete_topic_descriptor(runtime);
    if (participant > 0) dds_delete(participant);
}

const unsigned char *bench_cyclone_encode(bool dynamic, uint32_t version, const Bench_Telemetry *sample, uint32_t expected)
{
    const dds_topic_descriptor_t *desc = dynamic ? runtime : &Bench_Telemetry_desc;
    dds_ostream_t next;
    dds_ostream_init(&next,&alloc,expected,version);
    if (!dds_stream_write(&next,&alloc,(const char *)sample,desc->m_ops) || next.m_index != expected) {
        dds_ostream_fini(&next,&alloc);
        return NULL;
    }
    if (writer.m_buffer) dds_ostream_fini(&writer,&alloc);
    writer = next;
    return writer.m_buffer;
}

bool bench_cyclone_decode(bool dynamic, uint32_t version, Bench_Telemetry *out)
{
    // Only this process's own checked, little-endian, fixed-layout payloads.
    const dds_topic_descriptor_t *desc = dynamic ? runtime : &Bench_Telemetry_desc;
    dds_istream_t reader;
    dds_istream_init(&reader,writer.m_index,writer.m_buffer,version);
    bool ok = dds_stream_read(&reader,(char *)out,&alloc,desc->m_ops) != NULL &&
              reader.m_index == writer.m_index;
    dds_istream_fini(&reader);
    return ok;
}
