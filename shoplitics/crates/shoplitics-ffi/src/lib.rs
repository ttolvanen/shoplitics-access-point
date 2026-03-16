// C FFI for .NET P/Invoke
//
// Provides C-compatible functions for tag communication over DASH-7 radio protocol.
// Manages a tokio runtime internally, hidden from the C caller.

use std::ffi::{c_void, CStr, CString};
use std::os::raw::{c_char, c_int, c_uchar};
use std::ptr;

use shoplitics_transport::client::ClientError;
use shoplitics_transport::serial::{SerialConfig, SerialConnection};
use tokio::runtime::Runtime;
use tokio::time::Duration;

/// Error codes returned by FFI functions
#[repr(C)]
pub enum ShopliticsError {
    Ok = 0,
    InvalidArgument = -1,
    ConnectionFailed = -2,
    Timeout = -3,
    ProtocolError = -4,
    NotConnected = -5,
    InternalError = -99,
}

/// Map transport-layer errors to FFI error codes.
fn client_error_to_ffi(err: &ClientError) -> ShopliticsError {
    match err {
        ClientError::Timeout => ShopliticsError::Timeout,
        ClientError::NotOpen => ShopliticsError::NotConnected,
        ClientError::Busy => ShopliticsError::ProtocolError,
        ClientError::SendFailed(_) => ShopliticsError::ConnectionFailed,
        ClientError::Protocol(_) => ShopliticsError::ProtocolError,
        ClientError::Io(_) => ShopliticsError::ConnectionFailed,
        ClientError::MaxRetriesExceeded => ShopliticsError::Timeout,
    }
}

/// Opaque connection handle
#[allow(dead_code)]
pub struct ShopliticsConnection {
    runtime: Runtime,
    conn: SerialConnection,
    port: String,
    baud_rate: u32,
    connected: bool,
}

/// Callback function type for tag discovery.
/// Called once for each discovered tag with (tag_uid_hex, rssi, user_data).
pub type TagCallback = extern "C" fn(*const c_char, i8, *mut c_void);

/// Callback for read results.
/// Called with (file_id, offset, data_ptr, data_len, user_data).
pub type ReadCallback = extern "C" fn(u8, u8, *const c_uchar, usize, *mut c_void);

/// Callback for broadcast/anycast read results.
/// Called for each discovered tag with (tag_uid_hex, rssi, file_id, offset, data_ptr, data_len, user_data).
pub type BroadcastReadCallback =
    extern "C" fn(*const c_char, i8, u8, u8, *const c_uchar, usize, *mut c_void);

/// Connect to a DASH-7 access point via serial port.
/// Returns a connection handle, or null on failure.
#[no_mangle]
pub extern "C" fn shoplitics_connect(
    port: *const c_char,
    baud_rate: u32,
) -> *mut ShopliticsConnection {
    if port.is_null() {
        return ptr::null_mut();
    }
    let port_str = match unsafe { CStr::from_ptr(port) }.to_str() {
        Ok(s) => s.to_owned(),
        Err(_) => return ptr::null_mut(),
    };

    let runtime = match Runtime::new() {
        Ok(rt) => rt,
        Err(_) => return ptr::null_mut(),
    };

    let config = SerialConfig {
        port: port_str.clone(),
        baud_rate,
    };

    let serial_conn = match runtime.block_on(async { SerialConnection::open(&config) }) {
        Ok(c) => c,
        Err(_) => return ptr::null_mut(),
    };

    let conn = Box::new(ShopliticsConnection {
        runtime,
        conn: serial_conn,
        port: port_str,
        baud_rate,
        connected: true,
    });
    Box::into_raw(conn)
}

/// Disconnect and free the connection handle.
#[no_mangle]
pub extern "C" fn shoplitics_disconnect(conn: *mut ShopliticsConnection) {
    if !conn.is_null() {
        unsafe {
            let handle = Box::from_raw(conn);
            handle.conn.shutdown();
            // Runtime is dropped here, cleaning up any remaining tasks.
        }
    }
}

/// Check if connection is active.
/// Returns 1 if connected, 0 otherwise.
#[no_mangle]
pub extern "C" fn shoplitics_is_connected(conn: *const ShopliticsConnection) -> c_int {
    if conn.is_null() {
        return 0;
    }
    let conn = unsafe { &*conn };
    if conn.connected { 1 } else { 0 }
}

/// Query tags via inventory broadcast.
/// Calls the callback for each discovered tag.
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_query_tags(
    conn: *mut ShopliticsConnection,
    callback: TagCallback,
    user_data: *mut c_void,
) -> c_int {
    if conn.is_null() {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .inventory(true, Duration::from_secs(3))
            .await
    });

    match result {
        Ok(tags) => {
            for tag in &tags {
                let uid_hex: String = tag
                    .uid
                    .iter()
                    .map(|b| format!("{:02X}", b))
                    .collect();
                if let Ok(c_uid) = CString::new(uid_hex) {
                    callback(c_uid.as_ptr(), tag.rssi, user_data);
                }
            }
            ShopliticsError::Ok as c_int
        }
        Err(e) => client_error_to_ffi(&e) as c_int,
    }
}

/// Read an ISFB file from a tag.
///
/// # Arguments
/// * `conn` - Connection handle
/// * `tag_uid` - Hex string of the tag UID
/// * `file_id` - ISFB file ID to read
/// * `offset` - Byte offset within the file
/// * `length` - Number of bytes to read
/// * `out_data` - Buffer to write read data into
/// * `out_data_len` - Size of the output buffer; on return, set to actual bytes read
///
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_read_isfb(
    conn: *mut ShopliticsConnection,
    tag_uid: *const c_char,
    file_id: u8,
    offset: u16,
    length: u16,
    out_data: *mut c_uchar,
    out_data_len: *mut usize,
) -> c_int {
    if conn.is_null() || tag_uid.is_null() || out_data.is_null() || out_data_len.is_null() {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }
    let tag_str = match unsafe { CStr::from_ptr(tag_uid) }.to_str() {
        Ok(s) => s,
        Err(_) => return ShopliticsError::InvalidArgument as c_int,
    };

    let uid = match u64::from_str_radix(tag_str, 16) {
        Ok(v) => v,
        Err(_) => return ShopliticsError::InvalidArgument as c_int,
    };

    let buf_capacity = unsafe { *out_data_len };

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .read_file(uid, file_id, 0x00, offset, length)
            .await
    });

    match result {
        Ok(read_result) => {
            let copy_len = read_result.data.len().min(buf_capacity);
            unsafe {
                ptr::copy_nonoverlapping(read_result.data.as_ptr(), out_data, copy_len);
                *out_data_len = copy_len;
            }
            ShopliticsError::Ok as c_int
        }
        Err(e) => {
            unsafe {
                *out_data_len = 0;
            }
            client_error_to_ffi(&e) as c_int
        }
    }
}

/// Write data to an ISFB file on a tag.
///
/// # Arguments
/// * `conn` - Connection handle
/// * `tag_uid` - Hex string of the tag UID
/// * `file_id` - ISFB file ID to write
/// * `offset` - Byte offset within the file
/// * `data` - Pointer to data to write
/// * `data_len` - Number of bytes to write
///
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_write_isfb(
    conn: *mut ShopliticsConnection,
    tag_uid: *const c_char,
    file_id: u8,
    offset: u16,
    data: *const c_uchar,
    data_len: usize,
) -> c_int {
    if conn.is_null() || tag_uid.is_null() || (data.is_null() && data_len > 0) {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }
    let tag_str = match unsafe { CStr::from_ptr(tag_uid) }.to_str() {
        Ok(s) => s,
        Err(_) => return ShopliticsError::InvalidArgument as c_int,
    };

    let uid = match u64::from_str_radix(tag_str, 16) {
        Ok(v) => v,
        Err(_) => return ShopliticsError::InvalidArgument as c_int,
    };

    let data_slice = if data_len > 0 {
        unsafe { std::slice::from_raw_parts(data, data_len) }
    } else {
        &[]
    };

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .write_file(uid, file_id, 0x00, offset, data_slice)
            .await
    });

    match result {
        Ok(write_result) => {
            if write_result.error_code != 0 {
                ShopliticsError::ProtocolError as c_int
            } else {
                ShopliticsError::Ok as c_int
            }
        }
        Err(e) => client_error_to_ffi(&e) as c_int,
    }
}

/// Write data to the local gateway's ISFB file (no radio session).
///
/// Used to set encryption keys on the gateway before querying tags.
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_write_gateway_isfb(
    conn: *mut ShopliticsConnection,
    file_id: u8,
    offset: u16,
    data: *const c_uchar,
    data_len: usize,
) -> c_int {
    if conn.is_null() || (data.is_null() && data_len > 0) {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }

    let data_slice = if data_len > 0 {
        unsafe { std::slice::from_raw_parts(data, data_len) }
    } else {
        &[]
    };

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .gateway_write_file(file_id, offset, data_slice)
            .await
    });

    match result {
        Ok(write_result) => {
            if write_result.error_code != 0 {
                ShopliticsError::ProtocolError as c_int
            } else {
                ShopliticsError::Ok as c_int
            }
        }
        Err(e) => client_error_to_ffi(&e) as c_int,
    }
}

/// Broadcast read: discover tags by reading a file from all tags in range.
///
/// Calls the callback for each discovered tag with its UID, RSSI, and file data.
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_broadcast_read(
    conn: *mut ShopliticsConnection,
    file_id: u8,
    offset: u16,
    length: u16,
    comp_file_id: u8,
    comp_offset: u16,
    flood: c_int,
    timeout_ms: u32,
    callback: BroadcastReadCallback,
    user_data: *mut c_void,
) -> c_int {
    if conn.is_null() {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .broadcast_read(
                file_id,
                offset,
                length,
                comp_file_id,
                comp_offset,
                flood != 0,
                Duration::from_millis(timeout_ms as u64),
            )
            .await
    });

    match result {
        Ok(results) => {
            for r in &results {
                let uid_hex: String = r.tag_uid.iter().map(|b| format!("{:02X}", b)).collect();
                if let Ok(c_uid) = CString::new(uid_hex) {
                    callback(
                        c_uid.as_ptr(),
                        r.rssi,
                        r.file_id,
                        r.offset as u8,
                        r.data.as_ptr(),
                        r.data.len(),
                        user_data,
                    );
                }
            }
            ShopliticsError::Ok as c_int
        }
        Err(e) => client_error_to_ffi(&e) as c_int,
    }
}

/// Anycast read: discover tags with comparison query filter.
///
/// Like broadcast_read but adds a comparison condition (e.g., time > threshold).
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_anycast_read(
    conn: *mut ShopliticsConnection,
    file_id: u8,
    offset: u16,
    length: u16,
    comp_file_id: u8,
    comp_offset: u16,
    comp_type: u8,
    comp_params: u8,
    comp_data: *const c_uchar,
    comp_data_len: usize,
    flood: c_int,
    timeout_ms: u32,
    callback: BroadcastReadCallback,
    user_data: *mut c_void,
) -> c_int {
    if conn.is_null() || (comp_data.is_null() && comp_data_len > 0) {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }

    let comp_slice = if comp_data_len > 0 {
        unsafe { std::slice::from_raw_parts(comp_data, comp_data_len) }
    } else {
        &[]
    };

    let result = conn.runtime.block_on(async {
        conn.conn
            .comm()
            .anycast_read(
                file_id,
                offset,
                length,
                comp_file_id,
                comp_offset,
                comp_type,
                comp_params,
                comp_slice,
                flood != 0,
                Duration::from_millis(timeout_ms as u64),
            )
            .await
    });

    match result {
        Ok(results) => {
            for r in &results {
                let uid_hex: String = r.tag_uid.iter().map(|b| format!("{:02X}", b)).collect();
                if let Ok(c_uid) = CString::new(uid_hex) {
                    callback(
                        c_uid.as_ptr(),
                        r.rssi,
                        r.file_id,
                        r.offset as u8,
                        r.data.as_ptr(),
                        r.data.len(),
                        user_data,
                    );
                }
            }
            ShopliticsError::Ok as c_int
        }
        Err(e) => client_error_to_ffi(&e) as c_int,
    }
}

/// Configure session parameters for the connection.
///
/// Updates channel, synctrain length, and timeout values used for subsequent operations.
/// Returns 0 on success, negative error code on failure.
#[no_mangle]
pub extern "C" fn shoplitics_set_session_params(
    conn: *mut ShopliticsConnection,
    channel_id: u8,
    synctrain_length: u16,
    session_timeout: u16,
    dialog_timeout: u16,
) -> c_int {
    if conn.is_null() {
        return ShopliticsError::InvalidArgument as c_int;
    }
    let conn = unsafe { &mut *conn };
    if !conn.connected {
        return ShopliticsError::NotConnected as c_int;
    }

    let params = conn.conn.comm_mut().session_params_mut();
    params.channel_id = channel_id;
    params.synctrain_length = synctrain_length;
    params.session_timeout = session_timeout;
    params.dialog_response_timeout = dialog_timeout;

    ShopliticsError::Ok as c_int
}

/// Get the version string of the library.
/// Returns a static string pointer (do not free).
#[no_mangle]
pub extern "C" fn shoplitics_version() -> *const c_char {
    b"0.1.0\0".as_ptr() as *const c_char
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::ffi::CString;

    #[test]
    fn connect_null_port_returns_null() {
        let conn = shoplitics_connect(ptr::null(), 115200);
        assert!(conn.is_null());
    }

    #[test]
    fn is_connected_null_returns_zero() {
        assert_eq!(shoplitics_is_connected(ptr::null()), 0);
    }

    #[test]
    fn query_tags_null_conn() {
        extern "C" fn dummy_cb(_: *const c_char, _: i8, _: *mut c_void) {}
        let result = shoplitics_query_tags(ptr::null_mut(), dummy_cb, ptr::null_mut());
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn read_isfb_null_params() {
        // null conn
        let tag = CString::new("AABBCCDD").unwrap();
        let mut buf = [0u8; 64];
        let mut len: usize = buf.len();
        let result = shoplitics_read_isfb(
            ptr::null_mut(),
            tag.as_ptr(),
            1,
            0,
            32,
            buf.as_mut_ptr(),
            &mut len,
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);

        // null tag_uid
        let result = shoplitics_read_isfb(
            ptr::null_mut(),
            ptr::null(),
            1,
            0,
            32,
            buf.as_mut_ptr(),
            &mut len,
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);

        // null out_data
        let result = shoplitics_read_isfb(
            ptr::null_mut(),
            tag.as_ptr(),
            1,
            0,
            32,
            ptr::null_mut(),
            &mut len,
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);

        // null out_data_len
        let result = shoplitics_read_isfb(
            ptr::null_mut(),
            tag.as_ptr(),
            1,
            0,
            32,
            buf.as_mut_ptr(),
            ptr::null_mut(),
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn write_isfb_null_conn() {
        let tag = CString::new("AABBCCDD").unwrap();
        let data = [0u8; 4];
        let result = shoplitics_write_isfb(
            ptr::null_mut(),
            tag.as_ptr(),
            1,
            0,
            data.as_ptr(),
            data.len(),
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn write_gateway_isfb_null_conn() {
        let data = [0u8; 16];
        let result = shoplitics_write_gateway_isfb(
            ptr::null_mut(),
            0x0F,
            0,
            data.as_ptr(),
            data.len(),
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn write_gateway_isfb_null_data_nonzero_len() {
        let result = shoplitics_write_gateway_isfb(
            ptr::null_mut(),
            0x0F,
            0,
            ptr::null(),
            16,
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn broadcast_read_null_conn() {
        extern "C" fn dummy_cb(
            _: *const c_char, _: i8, _: u8, _: u8, _: *const c_uchar, _: usize, _: *mut c_void,
        ) {
        }
        let result = shoplitics_broadcast_read(
            ptr::null_mut(),
            0xD2, 0, 2, 0x03, 0,
            1, 3000,
            dummy_cb, ptr::null_mut(),
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn anycast_read_null_conn() {
        extern "C" fn dummy_cb(
            _: *const c_char, _: i8, _: u8, _: u8, _: *const c_uchar, _: usize, _: *mut c_void,
        ) {
        }
        let comp = [0u8; 4];
        let result = shoplitics_anycast_read(
            ptr::null_mut(),
            0xD2, 0, 2, 0x03, 0,
            0x01, 0x02,
            comp.as_ptr(), comp.len(),
            1, 3000,
            dummy_cb, ptr::null_mut(),
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn set_session_params_null_conn() {
        let result = shoplitics_set_session_params(
            ptr::null_mut(),
            0x1E, 100, 220, 200,
        );
        assert_eq!(result, ShopliticsError::InvalidArgument as c_int);
    }

    #[test]
    fn version_returns_valid_string() {
        let version_ptr = shoplitics_version();
        assert!(!version_ptr.is_null());
        let version = unsafe { CStr::from_ptr(version_ptr) }.to_str().unwrap();
        assert_eq!(version, "0.1.0");
    }

    // Hardware-dependent tests that require a real serial port.
    #[test]
    #[ignore]
    fn connect_and_disconnect() {
        let port = CString::new("/dev/ttyUSB0").unwrap();
        let conn = shoplitics_connect(port.as_ptr(), 115200);
        assert!(!conn.is_null());
        assert_eq!(shoplitics_is_connected(conn), 1);
        shoplitics_disconnect(conn);
    }

    #[test]
    #[ignore]
    fn query_tags_with_hardware() {
        extern "C" fn tag_cb(uid: *const c_char, rssi: i8, _: *mut c_void) {
            let uid_str = unsafe { CStr::from_ptr(uid) }.to_str().unwrap();
            eprintln!("discovered tag: {} rssi={}", uid_str, rssi);
        }
        let port = CString::new("/dev/ttyUSB0").unwrap();
        let conn = shoplitics_connect(port.as_ptr(), 921600);
        assert!(!conn.is_null());
        let result = shoplitics_query_tags(conn, tag_cb, ptr::null_mut());
        assert_eq!(result, ShopliticsError::Ok as c_int);
        shoplitics_disconnect(conn);
    }
}
