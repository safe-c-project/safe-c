//===-- AdbClient.cpp -----------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "AdbClient.h"

#include "lldb/Host/ConnectionFileDescriptor.h"
#include "lldb/Host/FileSystem.h"
#include "lldb/Utility/Connection.h"
#include "lldb/Utility/FileSpec.h"
#include "lldb/Utility/LLDBLog.h"
#include "lldb/Utility/Log.h"
#include "lldb/Utility/Status.h"
#include "lldb/Utility/Timeout.h"
#include "llvm/ADT/ArrayRef.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/Support/FileUtilities.h"
#include <array>
#include <chrono>

#include <climits>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace lldb;
using namespace lldb_private;
using namespace lldb_private::platform_android;
using namespace std::chrono;
using namespace llvm;

static constexpr llvm::StringLiteral kSocketNamespaceAbstract = "localabstract";
static constexpr llvm::StringLiteral kSocketNamespaceFileSystem =
    "localfilesystem";
const seconds kReadTimeout(20);
static constexpr llvm::StringLiteral kOKAY = "OKAY";
static constexpr llvm::StringLiteral kFAIL = "FAIL";
static constexpr llvm::StringLiteral kDATA = "DATA";
static constexpr llvm::StringLiteral kDONE = "DONE";
static constexpr llvm::StringLiteral kSEND = "SEND";
static constexpr llvm::StringLiteral kRECV = "RECV";
static constexpr llvm::StringLiteral kSTAT = "STAT";
static constexpr size_t kSyncPacketLen = 8;
static constexpr size_t kMaxPushData = 2 * 1024;
static constexpr uint32_t kDefaultMode = 0100770;

// Connection takes raw buffers and a Status out-parameter. These pass the
// bounds of a buffer the caller owns, and a Status it owns.
ADB_UNCHECKED static size_t
ReadFromConnection(Connection &conn, MutableArrayRef<char> dst,
                   const Timeout<std::micro> &timeout, ConnectionStatus &status,
                   Status &error) {
  return conn.Read(dst.data(), dst.size(), timeout, status, &error);
}

ADB_UNCHECKED static size_t WriteToConnection(Connection &conn, StringRef src,
                                              ConnectionStatus &status,
                                              Status &error) {
  return conn.Write(src.data(), src.size(), status, &error);
}

static Status ReadAllBytes(Connection &conn, MutableArrayRef<char> buffer) {
  Status error;
  ConnectionStatus status = eConnectionStatusSuccess;

  auto now = steady_clock::now();
  const auto deadline = now + kReadTimeout;
  size_t total_read_bytes = 0;
  while (total_read_bytes < buffer.size() && now < deadline) {
    auto read_bytes = ReadFromConnection(
        conn, buffer.drop_front(total_read_bytes),
        duration_cast<microseconds>(deadline - now), status, error);
    if (error.Fail())
      return error;
    total_read_bytes += read_bytes;
    if (status != eConnectionStatusSuccess)
      break;
    now = steady_clock::now();
  }
  if (total_read_bytes < buffer.size())
    error = Status::FromErrorStringWithFormat(
        "Unable to read requested number of bytes. Connection status: %d.",
        status);

  return error;
}

// The length prefix of an adb message: four hex digits, parsed as
// sscanf("%x") does.
ADB_UNCHECKED static unsigned
ParseAdbLength(const std::array<char, 5> &buffer) {
  unsigned int packet_len = 0;
  sscanf(buffer.data(), "%x", &packet_len);
  return packet_len;
}

// The length prefix of an adb message, as snprintf("%04x") into a 5-byte
// buffer wrote it: at least four lowercase hex digits, cut to the first four.
static std::string FormatAdbLength(size_t size) {
  static constexpr std::string_view kHexDigits = "0123456789abcdef";
  uint32_t value = static_cast<uint32_t>(static_cast<int>(size));
  std::string hex;
  do {
    hex.insert(0, 1, kHexDigits[value & 0xf]);
    value >>= 4;
  } while (value != 0);
  if (hex.size() < 4)
    hex.insert(0, 4 - hex.size(), '0');
  hex.resize(4);
  return hex;
}

// Sync protocol numbers are little endian.
static void AppendU32LE(std::string &out, uint32_t value) {
  for (int i = 0; i < 4; ++i)
    out.push_back(static_cast<char>((value >> (8 * i)) & 0xff));
}

static uint32_t ReadU32LE(const std::vector<char> &bytes, size_t offset) {
  uint32_t value = 0;
  for (size_t i = 0; i < 4; ++i)
    value |= uint32_t(static_cast<uint8_t>(bytes.at(offset + i))) << (8 * i);
  return value;
}

// Status::AsCString returns a raw pointer into the Status.
ADB_UNCHECKED static std::string ErrorText(const Status &error) {
  return ErrorText(error).c_str();
}

ADB_UNCHECKED static std::string CommandString(const char *command) {
  return command;
}

// FileSystem::Instance() is a global.
ADB_UNCHECKED static std::time_t ModificationTime(const FileSpec &file) {
  return llvm::sys::toTimeT(FileSystem::Instance().GetModificationTime(file));
}

static Status ReadAdbMessage(Connection &conn, std::vector<char> &message) {
  message.clear();

  std::array<char, 5> buffer = {};
  auto error = ReadAllBytes(conn, MutableArrayRef<char>(buffer).take_front(4));
  if (error.Fail())
    return error;

  unsigned int packet_len = ParseAdbLength(buffer);

  message.resize(packet_len, 0);
  error = ReadAllBytes(conn, message);
  if (error.Fail())
    message.clear();

  return error;
}

static Status GetResponseError(Connection &conn, StringRef response_id) {
  if (response_id != kFAIL)
    return Status::FromErrorStringWithFormat(
        "Got unexpected response id from adb: \"%s\"",
        response_id.str().c_str());

  std::vector<char> error_message;
  auto error = ReadAdbMessage(conn, error_message);
  if (!error.Success())
    return error;

  std::string error_str(error_message.begin(), error_message.end());
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log, "ADB error: %s", error_str.c_str());
  }
  return Status(error_str);
}

static Status ReadResponseStatus(Connection &conn) {
  std::vector<char> response_id(4);

  auto error = ReadAllBytes(conn, response_id);
  if (error.Fail())
    return error;

  // Stop at a NUL, as the C string compare this replaces did.
  std::string id(response_id.begin(), response_id.end());
  id.resize(std::min(id.find('\0'), id.size()));
  if (id != kOKAY)
    return GetResponseError(conn, id);

  return error;
}

static Status SendAdbMessage(Connection &conn, StringRef packet) {
  Status error;
  ConnectionStatus status;

  WriteToConnection(conn, FormatAdbLength(packet.size()), status, error);
  if (error.Fail())
    return error;

  WriteToConnection(conn, packet, status, error);
  return error;
}

// Connection::Connect takes a Status out-parameter.
ADB_UNCHECKED static Status ConnectToAdb(Connection &conn) {
  std::string port = "5037";
  if (const char *env_port = std::getenv("ANDROID_ADB_SERVER_PORT"))
    port = env_port;
  std::string uri = "connect://127.0.0.1:" + port;

  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log, "Connecting to ADB server at %s", uri.c_str());
  }

  Status error;
  conn.Connect(uri, &error);
  return error;
}

static Status EnterSyncMode(Connection &conn) {
  auto error = SendAdbMessage(conn, "sync:");
  if (error.Fail())
    return error;

  return ReadResponseStatus(conn);
}

static Status SelectTargetDevice(Connection &conn, StringRef device_id) {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOG(log, "Selecting device: {0}", device_id);
  }

  std::ostringstream msg;
  msg << "host:transport:" << device_id.str();

  auto error = SendAdbMessage(conn, msg.str());
  if (error.Fail())
    return error;

  return ReadResponseStatus(conn);
}

// The device ids in a host:devices reply: the first column of each non-empty
// line.
static void ParseDeviceList(const std::string &response,
                            AdbClient::DeviceIDList &device_list) {
  size_t start = 0;
  while (start < response.size()) {
    size_t end = response.find('\n', start);
    if (end == std::string::npos)
      end = response.size();
    if (end > start) {
      std::string line = response.substr(start, end - start);
      device_list.push_back(line.substr(0, line.find('\t')));
    }
    start = end + 1;
  }
}

// createStringError takes printf-style varargs.
ADB_UNCHECKED static llvm::Error SingleDeviceError(size_t count) {
  return createStringError(inconvertibleErrorCode(),
                           "Expected a single connected device, got instead "
                           "%zu - try setting 'ANDROID_SERIAL'",
                           count);
}

Expected<std::string> AdbClient::ResolveDeviceID(StringRef device_id) {
  std::string preferred_serial;
  if (!device_id.empty())
    preferred_serial = device_id.str();
  else if (const char *env_serial = std::getenv("ANDROID_SERIAL"))
    preferred_serial = env_serial;

  if (preferred_serial.empty()) {
    DeviceIDList connected_devices;

    auto GetDevices = [](DeviceIDList &device_list) -> Status {
      device_list.clear();

      // Create temporary ADB client for this operation only
      auto temp_conn = std::make_unique<ConnectionFileDescriptor>();
      auto error = ConnectToAdb(*temp_conn);
      if (error.Fail())
        return error;

      // NOTE: ADB closes the connection after host:devices response.
      // The connection is no longer valid
      error = SendAdbMessage(*temp_conn, "host:devices");
      if (error.Fail())
        return error;

      error = ReadResponseStatus(*temp_conn);
      if (error.Fail())
        return error;

      std::vector<char> in_buffer;
      error = ReadAdbMessage(*temp_conn, in_buffer);

      ParseDeviceList(std::string(in_buffer.begin(), in_buffer.end()),
                      device_list);
      return error;
    };

    Status error = GetDevices(connected_devices);
    if (error.Fail())
      return error.ToError();

    if (connected_devices.size() != 1)
      return SingleDeviceError(connected_devices.size());

    std::string resolved_device_id = std::move(connected_devices.front());
    ADB_UNCHECKED {
      Log *log = GetLog(LLDBLog::Platform);
      LLDB_LOGF(log, "AdbClient::ResolveDeviceID Resolved device ID: %s",
                resolved_device_id.c_str());
    }
    return resolved_device_id;
  }

  std::string resolved_device_id = preferred_serial;
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log, "AdbClient::ResolveDeviceID Resolved device ID: %s",
              resolved_device_id.c_str());
  }
  return resolved_device_id;
}

AdbClient::AdbClient(llvm::StringRef device_id)
    : m_device_id(device_id.str()),
      m_conn(std::make_unique<ConnectionFileDescriptor>()) {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log,
              "AdbClient::AdbClient(device_id='%s') - Creating AdbClient with "
              "device ID",
              device_id.str().c_str());
  }
  Connect();
}

AdbClient::AdbClient() : m_conn(std::make_unique<ConnectionFileDescriptor>()) {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(
        log,
        "AdbClient::AdbClient() - Creating AdbClient with default constructor");
  }
  Connect();
}

AdbClient::~AdbClient() {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log,
              "AdbClient::~AdbClient() - Destroying AdbClient for device: %s",
              m_device_id.c_str());
  }
}

llvm::StringRef AdbClient::GetDeviceID() const { return m_device_id; }

Status AdbClient::Connect() {
  if (m_conn->IsConnected())
    return Status();

  return ConnectToAdb(*m_conn);
}

Status AdbClient::SetPortForwarding(const uint16_t local_port,
                                    const uint16_t remote_port) {
  std::string message = "forward:tcp:" + std::to_string(local_port) +
                        ";tcp:" + std::to_string(remote_port);

  Status error = SendDeviceMessage(message);
  if (error.Fail())
    return error;

  return ReadResponseStatus(*m_conn);
}

Status
AdbClient::SetPortForwarding(const uint16_t local_port,
                             llvm::StringRef remote_socket_name,
                             const UnixSocketNamespace socket_namespace) {
  StringRef sock_namespace_str =
      (socket_namespace == UnixSocketNamespaceAbstract)
          ? kSocketNamespaceAbstract
          : kSocketNamespaceFileSystem;
  // The name ends at a NUL, and the message is cut to PATH_MAX - 1 bytes, as
  // when it was formatted with snprintf into a PATH_MAX buffer.
  std::string message = "forward:tcp:" + std::to_string(local_port) + ";" +
                        sock_namespace_str.str() + ":" +
                        std::string(remote_socket_name.str().c_str());
  if (message.size() >= PATH_MAX)
    message.resize(PATH_MAX - 1);

  Status error = SendDeviceMessage(message);
  if (error.Fail())
    return error;

  return ReadResponseStatus(*m_conn);
}

Status AdbClient::DeletePortForwarding(const uint16_t local_port) {
  std::string message = "killforward:tcp:" + std::to_string(local_port);

  Status error = SendDeviceMessage(message);
  if (error.Fail())
    return error;

  return ReadResponseStatus(*m_conn);
}

Status AdbClient::SendDeviceMessage(llvm::StringRef packet) {
  std::ostringstream msg;
  msg << "host-serial:" << m_device_id << ":" << packet.str();
  return SendAdbMessage(*m_conn, msg.str());
}

Status AdbClient::ReadMessageStream(std::vector<char> &message,
                                    milliseconds timeout) {
  auto start = steady_clock::now();
  message.clear();

  if (!m_conn)
    return Status::FromErrorString("No connection available");

  Status error;
  lldb::ConnectionStatus status = lldb::eConnectionStatusSuccess;
  std::array<char, 1024> buffer;
  while (error.Success() && status == lldb::eConnectionStatusSuccess) {
    auto end = steady_clock::now();
    auto elapsed = end - start;
    if (elapsed >= timeout)
      return Status::FromErrorString("Timed out");

    size_t n = ReadFromConnection(
        *m_conn, buffer, duration_cast<microseconds>(timeout - elapsed), status,
        error);
    for (size_t i = 0; i < n; ++i)
      message.push_back(buffer[i]);
  }
  return error;
}

Status AdbClient::internalShell(const char *command, milliseconds timeout,
                                std::vector<char> &output_buf) {
  output_buf.clear();

  // After host:transport, adb serves one request on the connection and closes
  // it when the shell command ends, so a connection an earlier command used
  // is dead (DownloadSymbolFile runs three commands on one client). Start
  // each command on a new connection.
  m_conn = std::make_unique<ConnectionFileDescriptor>();
  Connect();

  auto error = SelectTargetDevice(*m_conn, m_device_id);
  if (error.Fail())
    return Status::FromErrorStringWithFormat(
        "Failed to select target device: %s", ErrorText(error).c_str());

  std::string command_str = CommandString(command);
  error = SendAdbMessage(*m_conn, "shell:" + command_str);
  if (error.Fail())
    return error;

  error = ReadResponseStatus(*m_conn);
  if (error.Fail())
    return error;

  error = ReadMessageStream(output_buf, timeout);
  if (error.Fail())
    return error;

  // ADB doesn't propagate return code of shell execution - if
  // output starts with /system/bin/sh: most likely command failed.
  static constexpr llvm::StringLiteral kShellPrefix = "/system/bin/sh:";
  if (output_buf.size() > kShellPrefix.size()) {
    std::string output(output_buf.begin(), output_buf.end());
    if (StringRef(output).starts_with(kShellPrefix))
      return Status::FromErrorStringWithFormat(
          "Shell command %s failed: %s", command_str.c_str(), output.c_str());
  }

  return Status();
}

Status AdbClient::Shell(const char *command, milliseconds timeout,
                        std::string *output) {
  std::vector<char> output_buffer;
  auto error = internalShell(command, timeout, output_buffer);
  if (error.Fail())
    return error;

  if (output)
    output->assign(output_buffer.begin(), output_buffer.end());
  return error;
}

// raw_fd_ostream takes its path as a Twine, and writes from a raw pointer.
ADB_UNCHECKED static Status
WriteOutputFile(const std::string &output_filename,
                const std::vector<char> &output_buffer) {
  std::error_code EC;
  llvm::raw_fd_ostream dst(output_filename, EC, llvm::sys::fs::OF_None);
  if (EC)
    return Status::FromErrorStringWithFormat("Unable to open local file %s",
                                             output_filename.c_str());

  dst.write(output_buffer.data(), output_buffer.size());
  dst.close();
  if (dst.has_error())
    return Status::FromErrorStringWithFormat("Failed to write file %s",
                                             output_filename.c_str());
  return Status();
}

Status AdbClient::ShellToFile(const char *command, milliseconds timeout,
                              const FileSpec &output_file_spec) {
  std::vector<char> output_buffer;
  auto error = internalShell(command, timeout, output_buffer);
  if (error.Fail())
    return error;

  return WriteOutputFile(output_file_spec.GetPath(), output_buffer);
}

Status AdbSyncService::PullFileImpl(const FileSpec &remote_file,
                                    const FileSpec &local_file) {
  const auto local_file_path = local_file.GetPath();
  llvm::FileRemover local_file_remover(local_file_path);

  std::error_code EC;
  llvm::raw_fd_ostream dst(local_file_path, EC, llvm::sys::fs::OF_None);
  if (EC)
    return Status::FromErrorStringWithFormat("Unable to open local file %s",
                                             local_file_path.c_str());

  const auto remote_file_path = remote_file.GetPath(false);
  auto error = SendSyncRequest(kRECV, remote_file_path);
  if (error.Fail())
    return error;

  std::vector<char> chunk;
  bool eof = false;
  while (!eof) {
    error = PullFileChunk(chunk, eof);
    if (error.Fail())
      return error;
    if (!eof)
      dst.write(chunk.data(), chunk.size());
  }
  dst.close();
  if (dst.has_error())
    return Status::FromErrorStringWithFormat("Failed to write file %s",
                                             local_file_path.c_str());

  local_file_remover.releaseFile();
  return error;
}

Status AdbSyncService::PushFileImpl(const FileSpec &local_file,
                                    const FileSpec &remote_file) {
  const auto local_file_path(local_file.GetPath());
  std::ifstream src(local_file_path.c_str(), std::ios::in | std::ios::binary);
  if (!src.is_open())
    return Status::FromErrorStringWithFormat("Unable to open local file %s",
                                             local_file_path.c_str());

  std::stringstream file_description;
  file_description << remote_file.GetPath(false).c_str() << "," << kDefaultMode;
  std::string file_description_str = file_description.str();
  auto error = SendSyncRequest(kSEND, file_description_str);
  if (error.Fail())
    return error;

  std::string chunk(kMaxPushData, 0);
  while (!src.eof() && !src.read(chunk.data(), chunk.size()).bad()) {
    size_t chunk_size = src.gcount();
    error = SendSyncRequest(kDATA, StringRef(chunk).take_front(chunk_size));
    if (error.Fail())
      return Status::FromErrorStringWithFormat("Failed to send file chunk: %s",
                                               ErrorText(error).c_str());
  }
  error = SendSyncHeader(kDONE, ModificationTime(local_file));
  if (error.Fail())
    return error;

  std::string response_id;
  uint32_t data_len = 0;
  error = ReadSyncHeader(response_id, data_len);
  if (error.Fail())
    return Status::FromErrorStringWithFormat("Failed to read DONE response: %s",
                                             ErrorText(error).c_str());
  if (response_id == kFAIL) {
    std::vector<char> error_message(data_len);
    error = ReadAllBytes(*m_conn, error_message);
    if (error.Fail())
      return Status::FromErrorStringWithFormat(
          "Failed to read DONE error message: %s", ErrorText(error).c_str());
    return Status::FromErrorStringWithFormat(
        "Failed to push file: %s",
        std::string(error_message.begin(), error_message.end()).c_str());
  } else if (response_id != kOKAY)
    return Status::FromErrorStringWithFormat("Got unexpected DONE response: %s",
                                             response_id.c_str());

  // If there was an error reading the source file, finish the adb file
  // transfer first so that adb isn't expecting any more data.
  if (src.bad())
    return Status::FromErrorStringWithFormat("Failed read on %s",
                                             local_file_path.c_str());
  return error;
}

Status AdbSyncService::StatImpl(const FileSpec &remote_file, uint32_t &mode,
                                uint32_t &size, uint32_t &mtime) {
  const std::string remote_file_path(remote_file.GetPath(false));
  auto error = SendSyncRequest(kSTAT, remote_file_path);
  if (error.Fail())
    return Status::FromErrorStringWithFormat("Failed to send request: %s",
                                             ErrorText(error).c_str());

  static constexpr size_t stat_len = kSTAT.size();
  static constexpr size_t response_len = stat_len + (sizeof(uint32_t) * 3);

  std::vector<char> buffer(response_len);
  error = ReadAllBytes(*m_conn, buffer);
  if (error.Fail())
    return Status::FromErrorStringWithFormat("Failed to read response: %s",
                                             ErrorText(error).c_str());

  // The response is not NUL-terminated: print only the command id.
  std::string command(buffer.begin(), buffer.end());
  command.resize(stat_len);
  if (command != kSTAT)
    return Status::FromErrorStringWithFormat("Got invalid stat command: %s",
                                             command.c_str());

  mode = ReadU32LE(buffer, stat_len);
  size = ReadU32LE(buffer, stat_len + 4);
  mtime = ReadU32LE(buffer, stat_len + 8);
  return Status();
}

Status AdbSyncService::PullFile(const FileSpec &remote_file,
                                const FileSpec &local_file) {
  return PullFileImpl(remote_file, local_file);
}

Status AdbSyncService::PushFile(const FileSpec &local_file,
                                const FileSpec &remote_file) {
  return PushFileImpl(local_file, remote_file);
}

Status AdbSyncService::Stat(const FileSpec &remote_file, uint32_t &mode,
                            uint32_t &size, uint32_t &mtime) {
  return StatImpl(remote_file, mode, size, mtime);
}

bool AdbSyncService::IsConnected() const {
  return m_conn && m_conn->IsConnected();
}

AdbSyncService::AdbSyncService(const std::string device_id)
    : m_conn(std::make_unique<ConnectionFileDescriptor>()),
      m_device_id(device_id) {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(log,
              "AdbSyncService::AdbSyncService() - Creating AdbSyncService for "
              "device: %s",
              m_device_id.c_str());
  }
}

AdbSyncService::~AdbSyncService() {
  ADB_UNCHECKED {
    Log *log = GetLog(LLDBLog::Platform);
    LLDB_LOGF(
        log,
        "AdbSyncService::~AdbSyncService() - Destroying AdbSyncService for "
        "device: %s",
        m_device_id.c_str());
  }
}

Status AdbSyncService::SendSyncHeader(llvm::StringRef request_id,
                                      const uint32_t data_len) {
  std::string header = request_id.str();
  AppendU32LE(header, data_len);
  Status error;
  ConnectionStatus status;
  WriteToConnection(*m_conn, StringRef(header).take_front(kSyncPacketLen),
                    status, error);
  return error;
}

Status AdbSyncService::SendSyncRequest(llvm::StringRef request_id,
                                       llvm::StringRef data) {
  Status error = SendSyncHeader(request_id, data.size());
  if (error.Fail())
    return error;

  ConnectionStatus status;
  WriteToConnection(*m_conn, data, status, error);
  return error;
}

Status AdbSyncService::ReadSyncHeader(std::string &response_id,
                                      uint32_t &data_len) {
  std::vector<char> buffer(kSyncPacketLen);

  auto error = ReadAllBytes(*m_conn, buffer);
  if (error.Success()) {
    response_id.assign(buffer.begin(), buffer.end());
    response_id.resize(4);
    data_len = ReadU32LE(buffer, 4);
  }

  return error;
}

Status AdbSyncService::PullFileChunk(std::vector<char> &buffer, bool &eof) {
  buffer.clear();

  std::string response_id;
  uint32_t data_len = 0;
  auto error = ReadSyncHeader(response_id, data_len);
  if (error.Fail())
    return error;

  if (response_id == kDATA) {
    buffer.resize(data_len, 0);
    error = ReadAllBytes(*m_conn, buffer);
    if (error.Fail())
      buffer.clear();
  } else if (response_id == kDONE) {
    eof = true;
  } else if (response_id == kFAIL) {
    std::vector<char> error_message(data_len);
    error = ReadAllBytes(*m_conn, error_message);
    if (error.Fail())
      return Status::FromErrorStringWithFormat(
          "Failed to read pull error message: %s", ErrorText(error).c_str());
    return Status::FromErrorStringWithFormat(
        "Failed to pull file: %s",
        std::string(error_message.begin(), error_message.end()).c_str());
  } else
    return Status::FromErrorStringWithFormat(
        "Pull failed with unknown response: %s", response_id.c_str());

  return Status();
}

Status AdbSyncService::SetupSyncConnection() {
  Status error = ConnectToAdb(*m_conn);
  if (error.Fail())
    return error;

  error = SelectTargetDevice(*m_conn, m_device_id);
  if (error.Fail())
    return error;

  error = EnterSyncMode(*m_conn);
  return error;
}
