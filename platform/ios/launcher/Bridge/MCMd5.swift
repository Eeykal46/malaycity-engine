//
//  MCMd5.swift
//  MalayCity
//
//  MD5 fail berperingkat. Guna CryptoKit (iOS 13+) supaya tiada jambatan
//  CommonCrypto manual. MD5 di sini BUKAN untuk keselamatan - ia
//  checksum integriti fail dari manifest, sama seperti Android.
//

import CryptoKit
import Foundation

final class MCMd5 {

    private var hasher = Insecure.MD5()

    func update(_ data: Data) {
        hasher.update(data: data)
    }

    /// @return hex huruf kecil, 32 aksara (McDownloader.hex).
    func finalize() -> String {
        return hasher.finalize().map { String(format: "%02x", $0) }.joined()
    }

    /// Hash seluruh fail secara berperingkat. `onChunk` dipanggil dengan
    /// bilangan bait yang dibaca, untuk kemajuan fasa "verify".
    @discardableResult
    static func hashFile(at url: URL, into md5: MCMd5,
                         onChunk: (Int64) -> Void = { _ in }) throws -> Int64 {
        let handle = try FileHandle(forReadingFrom: url)
        defer { try? handle.close() }
        var total: Int64 = 0
        while true {
            let chunk = try handle.read(upToCount: 1 << 16) ?? Data()
            if chunk.isEmpty { break }
            md5.update(chunk)
            total += Int64(chunk.count)
            onChunk(Int64(chunk.count))
        }
        return total
    }
}
