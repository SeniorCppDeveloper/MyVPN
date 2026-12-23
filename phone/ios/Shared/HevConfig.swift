import Foundation

enum HevConfig {
    static func yaml(socksPort: Int) -> String {
        """
        tunnel:
          name: tun0
          mtu: 1400
          ipv4: 10.10.0.2
        socks5:
          port: \(socksPort)
          address: 127.0.0.1
          udp: 'udp'
        misc:
          tcp-read-write-timeout: 60000
          udp-read-write-timeout: 30000
          log-level: error
        """
    }
}
