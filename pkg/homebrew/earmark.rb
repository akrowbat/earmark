class Earmark < Formula
  desc "Command-line audio metadata editor"
  homepage "https://example.org/earmark"
  url "https://example.org/earmark/releases/download/v0.1.0/earmark-0.1.0.tar.gz"
  sha256 "SKIP"
  license "MIT"

  depends_on "cmake" => :build
  depends_on "taglib"
  depends_on "libmagic"

  def install
    mkdir "build" do
      system "cmake", "..", *std_cmake_args
      system "make"
      bin.install "earmark"
    end
    man1.install "man/earmark.1"
    prefix.install "README.md"
  end

  test do
    system "#{bin}/earmark", "--version"
  end
end
