// SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
// SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
// See LICENSE for personal study rights and restrictions on use and distribution.
// Standalone OpenDDS peer. All user data goes through OpenDDS IDL support.
#include "ReadingTypeSupportImpl.h"
#include <dds/Version.h>
#include <dds/DCPS/Marked_Default_Qos.h>
#include <dds/DCPS/Service_Participant.h>
#include <dds/DCPS/StaticIncludes.h>
#if OPENDDS_DO_MANUAL_STATIC_INCLUDES
#  include <dds/DCPS/RTPS/RtpsDiscovery.h>
#  include <dds/DCPS/transport/rtps_udp/RtpsUdp.h>
#endif
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>

static_assert(OPENDDS_MAJOR_VERSION == 3 && OPENDDS_MINOR_VERSION == 34 &&
              OPENDDS_MICRO_VERSION == 0, "OpenDDS release mismatch");

namespace {
const char type_name[] = "R23Interop::Reading";
const char* const label = std::getenv("B31_TRACE") && std::getenv("B31_LABEL") ?
  std::getenv("B31_LABEL") : "DDS-XTypes";
using Clock = std::chrono::steady_clock;

void check(DDS::ReturnCode_t result, const char* operation)
{
  if (result != DDS::RETCODE_OK) {
    throw std::runtime_error(std::string(operation) + " returned " + std::to_string(result));
  }
}

template<class Qos>
void configure(Qos& qos, DDS::DataRepresentationId_t representation)
{
  qos.reliability.kind = DDS::RELIABLE_RELIABILITY_QOS;
  qos.durability.kind = DDS::VOLATILE_DURABILITY_QOS;
  qos.representation.value.length(1);
  qos.representation.value[0] = representation;
}

template<class Poll>
void wait_for(Poll ready, unsigned seconds, const char* operation)
{
  const auto deadline = Clock::now() + std::chrono::seconds(seconds);
  do {
    if (ready()) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
  } while (Clock::now() < deadline);
  throw std::runtime_error(std::string(operation) + " timed out");
}

void send(DDS::DomainParticipant_ptr participant, DDS::Topic_ptr topic,
          DDS::DataRepresentationId_t representation)
{
  DDS::Publisher_var publisher = participant->create_publisher(
    PUBLISHER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
  if (!publisher) throw std::runtime_error("create_publisher");
  DDS::DataWriterQos qos;
  check(publisher->get_default_datawriter_qos(qos), "get_default_datawriter_qos");
  configure(qos, representation);
  DDS::DataWriter_var endpoint = publisher->create_datawriter(
    topic, qos, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
  if (!endpoint) throw std::runtime_error("create_datawriter");
  R23Interop::ReadingDataWriter_var writer = R23Interop::ReadingDataWriter::_narrow(endpoint);
  if (!writer) throw std::runtime_error("ReadingDataWriter narrow");
  wait_for([&] {
    DDS::PublicationMatchedStatus status;
    check(endpoint->get_publication_matched_status(status), "publication match");
    return status.current_count > 0;
  }, 20, "writer match");

  R23Interop::Reading value;
  value.serial_no = -73;
  value.flags = 0x12345678u;
  value.label = label;
  check(writer->write(value, DDS::HANDLE_NIL), "write");
  const DDS::Duration_t timeout = {8, 0};
  check(endpoint->wait_for_acknowledgments(timeout), "acknowledgment");
  std::this_thread::sleep_for(std::chrono::milliseconds(500));
}

void receive(DDS::DomainParticipant_ptr participant, DDS::Topic_ptr topic,
             DDS::DataRepresentationId_t representation)
{
  DDS::Subscriber_var subscriber = participant->create_subscriber(
    SUBSCRIBER_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
  if (!subscriber) throw std::runtime_error("create_subscriber");
  DDS::DataReaderQos qos;
  check(subscriber->get_default_datareader_qos(qos), "get_default_datareader_qos");
  configure(qos, representation);
  DDS::DataReader_var endpoint = subscriber->create_datareader(
    topic, qos, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
  if (!endpoint) throw std::runtime_error("create_datareader");
  R23Interop::ReadingDataReader_var reader = R23Interop::ReadingDataReader::_narrow(endpoint);
  if (!reader) throw std::runtime_error("ReadingDataReader narrow");
  wait_for([&] {
    DDS::SubscriptionMatchedStatus status;
    check(endpoint->get_subscription_matched_status(status), "subscription match");
    return status.current_count > 0;
  }, 20, "reader match");

  wait_for([&] {
    R23Interop::Reading value;
    DDS::SampleInfo info;
    const DDS::ReturnCode_t rc = reader->take_next_sample(value, info);
    if (rc == DDS::RETCODE_NO_DATA) return false;
    check(rc, "take_next_sample");
    if (!info.valid_data) return false;
    if (value.serial_no != -73 || value.flags != 0x12345678u ||
        !value.label.in() || std::strcmp(value.label.in(), label) != 0) {
      throw std::runtime_error("Reading field mismatch");
    }
    return true;
  }, 8, "reader data");
  // Keep the reliable reader alive through the writer's heartbeat.
  std::this_thread::sleep_for(std::chrono::milliseconds(750));
}
}

int main(int argc, char* argv[])
{
  if (argc != 5) return 2;
  const std::string role(argv[1]), version(argv[2]);
  char* end = 0;
  const long domain = std::strtol(argv[3], &end, 10);
  if ((role != "writer" && role != "reader") || (version != "1" && version != "2") ||
      end == argv[3] || *end || domain < 0 || domain > 232 || !*argv[4]) return 2;

  DDS::DomainParticipantFactory_var factory;
  DDS::DomainParticipant_var participant;
  bool passed = false;
  try {
    int count = 3;
    char option[] = "-DCPSConfigFile";
    char config[] = "rtps.ini";
    char* args[] = {argv[0], option, config, 0};
    factory = TheParticipantFactoryWithArgs(count, args);
    if (!factory) throw std::runtime_error("create factory");
    participant = factory->create_participant(
      domain, PARTICIPANT_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!participant) throw std::runtime_error("create_participant");
    R23Interop::ReadingTypeSupport_var support = new R23Interop::ReadingTypeSupportImpl;
    check(support->register_type(participant, type_name), "register_type");
    DDS::Topic_var topic = participant->create_topic(
      argv[4], type_name, TOPIC_QOS_DEFAULT, 0, OpenDDS::DCPS::DEFAULT_STATUS_MASK);
    if (!topic) throw std::runtime_error("create_topic");
    const DDS::DataRepresentationId_t rep = version == "1" ?
      DDS::XCDR_DATA_REPRESENTATION : DDS::XCDR2_DATA_REPRESENTATION;
    if (role == "writer") send(participant, topic, rep);
    else receive(participant, topic, rep);
    passed = true;
  } catch (const std::exception& e) {
    std::cerr << "OpenDDS " << role << " XCDR" << version << " " << e.what() << '\n';
  } catch (const CORBA::Exception& e) {
    e._tao_print_exception("OpenDDS");
  }
  if (participant) {
    if (participant->delete_contained_entities() != DDS::RETCODE_OK) passed = false;
    if (factory->delete_participant(participant) != DDS::RETCODE_OK) passed = false;
  }
  if (factory && TheServiceParticipant->shutdown() != DDS::RETCODE_OK) passed = false;
  if (!passed) return 1;
  std::cout << "peer=opendds role=" << role << " xcdr=" << version
            << " matched=1 serial_no=-73 flags=0x12345678 label=" << label << " verified=1\n";
  return 0;
}
