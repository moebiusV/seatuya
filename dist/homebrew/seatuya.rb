# Homebrew formula for seatuya.  Copy to a tap's Formula/ directory.
class Seatuya < Formula
  desc "C library for local Tuya device communication"
  homepage "https://github.com/MAINTAINER/seatuya"
  url "https://github.com/MAINTAINER/seatuya/releases/download/v0.2.0/seatuya-0.2.0.tar.gz"
  sha256 "0000000000000000000000000000000000000000000000000000000000000000"
  license all_of: ["ISC", "MIT", "Unlicense"]

  def install
    system "./configure", *std_configure_args
    system "make"
    system "make", "install"
  end

  test do
    assert_match "0.2.0", shell_output("grep -r 0.2.0 #{include}/seatuya/seatuya.h")
  end
end
