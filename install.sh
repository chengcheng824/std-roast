#!/bin/bash
set -e

GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

echo "🔥 Installing std::roast..."

OS=$(uname -s | tr '[:upper:]' '[:lower:]')
ARCH=$(uname -m)

if [ "$ARCH" = "x86_64" ]; then
    ARCH="amd64"
elif [ "$ARCH" = "aarch64" ] || [ "$ARCH" = "arm64" ]; then
    ARCH="arm64"
else
    echo -e "${RED}Unsupported architecture: $ARCH${NC}"
    exit 1
fi

# ⚠️ 务必把下面的 YOUR_USERNAME 替换成你的真实 GitHub 用户名！
REPO="chengcheng826/std-roast" 
URL="https://github.com/${REPO}/releases/latest/download/std-roast-${OS}-${ARCH}.tar.gz"

echo "Downloading from $URL..."
curl -sSL "$URL" | tar xz -C /tmp/

sudo mv /tmp/std-roast /usr/local/bin/
sudo chmod +x /usr/local/bin/std-roast

echo -e "${GREEN}✅ std::roast installed successfully!${NC}"
echo "Run 'std-roast init' in your git repo to start getting roasted."