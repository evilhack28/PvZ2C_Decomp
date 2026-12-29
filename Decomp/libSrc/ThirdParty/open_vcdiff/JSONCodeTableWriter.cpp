//
//  JSONCodeTableWriter.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-10-14.
//  Based on open-vcdiff (Apache License 2.0, Copyright Google Inc.).
//

#include "open_vcdiff/config.h"
#include <stdio.h>
#include <string.h>
#include <sstream>
#include <string>
#include "open_vcdiff/jsonwriter.h"
#include "open_vcdiff/logging.h"
#include "open_vcdiff/google/output_string.h"

namespace open_vcdiff {

/////////////// Lifecycle ///////////////

JSONCodeTableWriter::JSONCodeTableWriter()
  : output_called_(false) {}
JSONCodeTableWriter::~JSONCodeTableWriter() {}

bool JSONCodeTableWriter::Init(size_t /*dictionary_size*/) {
  output_ = "[";
  target_length_ = 0;
  return true;
}

/////////////// Logic ///////////////

void JSONCodeTableWriter::Output(OutputStringInterface* out) {
  output_called_ = true;
  out->append(output_.data(), output_.size());
  output_ = "";
  target_length_ = 0;
}

void JSONCodeTableWriter::FinishEncoding(OutputStringInterface* out) {
  if (output_called_) {
    out->append("]", 1);
  }
}

void JSONCodeTableWriter::Add(const char* data, size_t size) {
  output_.push_back('\"');
  JSONEscape(data, size, &output_);
  output_.append("\",", 2);
  target_length_ += size;
}

void JSONCodeTableWriter::Copy(int32_t offset, size_t size) {
  std::ostringstream copy_code;
  copy_code << offset << "," << size << ",";
  output_.append(copy_code.str());
  target_length_ += size;
}

void JSONCodeTableWriter::Run(size_t size, unsigned char byte) {
  output_.push_back('\"');
  output_.append(string(size, byte).data(), size);
  output_.append("\",", 2);
  target_length_ += size;
}

size_t JSONCodeTableWriter::target_length() const {
  return target_length_;
}

void JSONCodeTableWriter::WriteHeader(OutputStringInterface *,
                                      VCDiffFormatExtensionFlags) {
  // The JSON format does not need a header.
}

}
