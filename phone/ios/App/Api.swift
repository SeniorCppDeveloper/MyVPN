import CryptoKit
import Foundation
import Security

struct ApiResult {
    let ok: Bool
    let code: Int
    let json: [String: Any]?
    let error: String?
}

final class PinnedDelegate: NSObject, URLSessionDelegate {
    func urlSession(
        _ session: URLSession,
        didReceive challenge: URLAuthenticationChallenge,
        completionHandler: @escaping (URLSession.AuthChallengeDisposition, URLCredential?) -> Void
    ) {
        guard challenge.protectionSpace.authenticationMethod == NSURLAuthenticationMethodServerTrust,
              let trust = challenge.protectionSpace.serverTrust,
              SecTrustGetCertificateCount(trust) > 0,
              let cert = SecTrustGetCertificateAtIndex(trust, 0) else {
            completionHandler(.cancelAuthenticationChallenge, nil)
            return
        }
        let der = SecCertificateCopyData(cert) as Data
        let hex = SHA256.hash(data: der).map { String(format: "%02x", $0) }.joined()
        if hex == Cfg.certSHA256 {
            completionHandler(.useCredential, URLCredential(trust: trust))
        } else {
            completionHandler(.cancelAuthenticationChallenge, nil)
        }
    }
}

enum Api {
    private static let session: URLSession = {
        let conf = URLSessionConfiguration.default
        conf.timeoutIntervalForRequest = 15
        conf.timeoutIntervalForResource = 30
        return URLSession(configuration: conf, delegate: PinnedDelegate(), delegateQueue: nil)
    }()

    static func call(
        _ method: String,
        _ path: String,
        token: String? = nil,
        body: [String: Any]? = nil,
        completion: @escaping (ApiResult) -> Void
    ) {
        guard let url = URL(string: Cfg.apiURL + path) else {
            completion(ApiResult(ok: false, code: 0, json: nil, error: "Нет связи с сервером"))
            return
        }
        var request = URLRequest(url: url)
        request.httpMethod = method
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")
        if let token = token, !token.isEmpty {
            request.setValue("Bearer " + token, forHTTPHeaderField: "Authorization")
        }
        if let body = body {
            request.httpBody = try? JSONSerialization.data(withJSONObject: body)
        }
        let task = session.dataTask(with: request) { data, response, error in
            if let error = error {
                completion(ApiResult(ok: false, code: 0, json: nil,
                                     error: "Нет связи с сервером: " + error.localizedDescription))
                return
            }
            let code = (response as? HTTPURLResponse)?.statusCode ?? 0
            var obj: [String: Any]? = nil
            if let data = data {
                obj = (try? JSONSerialization.jsonObject(with: data)) as? [String: Any]
            }
            if (200..<300).contains(code) {
                completion(ApiResult(ok: true, code: code, json: obj ?? [:], error: nil))
            } else {
                let detail = obj?["detail"] as? String
                completion(ApiResult(ok: false, code: code, json: obj,
                                     error: detail ?? "Ошибка сервера (\(code))"))
            }
        }
        task.resume()
    }
}
