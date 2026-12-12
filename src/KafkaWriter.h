/*
 * Copyright 2020-2025 Zeek-Kafka
 * Copyright 2015-2020 The Apache Software Foundation
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ZEEK_PLUGIN_KAFKA_KAFKAWRITER_H
#define ZEEK_PLUGIN_KAFKA_KAFKAWRITER_H

#include <librdkafka/rdkafkacpp.h>
#include <map>
#include <string>

#include <zeek/Desc.h>
#include <zeek/logging/WriterBackend.h>
#include <zeek/threading/Formatter.h>
#include <zeek/threading/formatters/JSON.h>

#include "TaggedJSON.h"
#include "kafka.bif.h"

namespace RdKafka {
class Conf;
class Producer;
class Topic;
} // namespace RdKafka

namespace zeek::logging::writer {

/**
 * A logging writer that sends data to a Kafka broker.
 */
class KafkaWriter : public WriterBackend {

public:
  explicit KafkaWriter(WriterFrontend *frontend);
  ~KafkaWriter();

  static WriterBackend *Instantiate(WriterFrontend *frontend) {
    return new KafkaWriter(frontend);
  }

protected:
  virtual bool DoInit(const WriterBackend::WriterInfo &info, int num_fields,
                      const threading::Field *const *fields);
  virtual bool DoWrite(int num_fields, const threading::Field *const *fields,
                       threading::Value **vals);
  virtual bool DoSetBuf(bool enabled);
  virtual bool DoRotate(const char *rotated_path, double open, double close,
                        bool terminating);
  virtual bool DoFlush(double network_time);
  virtual bool DoFinish(double network_time);
  virtual bool DoHeartbeat(double network_time, double current_time);

private:
  /**
   * Receives librdkafka's per-message delivery result. Without it, a message
   * that fails after produce() has accepted it (e.g. message.timeout.ms
   * expiring while brokers are unreachable) is dropped silently.
   */
  class DeliveryReport : public RdKafka::DeliveryReportCb {
  public:
    explicit DeliveryReport(KafkaWriter *writer) : writer(writer) {}
    void dr_cb(RdKafka::Message &message) override;

  private:
    KafkaWriter *writer;
  };

  std::mutex producer_mutex;
  std::mutex config_mutex;
  std::string GetConfigValue(const WriterInfo &info,
                             const std::string name) const;
  void raise_topic_resolved_event(const std::string topic);
  static const std::string default_topic_key;
  std::string stream_id;
  bool tag_json;
  bool mocking;
  std::string json_timestamps;
  std::map<std::string, std::string> kafka_conf;
  std::map<std::string, std::string> additional_message_values;
  std::string topic_name;
  std::string topic_name_override;
  std::string key_name;          // 存储 key 配置 (static key, fallback for key_column)
  std::string key_name_override; // 用于存储 key 配置的覆盖值
  std::string key_column;          // name of the log column used as message key
  std::string key_column_override; // per-filter override of key_column
  int key_column_index;            // index of key_column in fields (-1: unset or not found)
  std::string stream_name;       // 存储 日志类型 配置
  std::map<std::string, std::string> headers; // 存储 Headers 配置
  RdKafka::Headers *
  CreateHeaders(); // 辅助方法 将 Headers 配置转换为 RdKafka::Headers 对象
  threading::Formatter *formatter;
  RdKafka::Producer *producer;
  RdKafka::Topic *topic;
  RdKafka::Conf *conf;
  RdKafka::Conf *topic_conf;
  DeliveryReport delivery_report;
};

} // namespace zeek::logging::writer

#endif
