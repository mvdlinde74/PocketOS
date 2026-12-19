# Version must match npm Playwright and PocketOS interactive CI.
FROM mcr.microsoft.com/playwright:v1.51.1-noble
WORKDIR /opt/pocketos
RUN npm install --prefix /opt/pocketos --ignore-scripts --no-audit --no-fund --save-exact playwright@1.51.1 pngjs@7.0.0 \
    && npm cache clean --force
COPY acceptance/LLM-ChatGPT/ acceptance/LLM-ChatGPT/
COPY license/crown.svg license/crown.svg
# Chromium is preinstalled in the version-matched base image. No browser
# download, registry credentials or host browser profile at test runtime.
ENV HOME=/tmp PLAYWRIGHT_BROWSERS_PATH=/ms-playwright
USER pwuser
ENTRYPOINT ["node","acceptance/LLM-ChatGPT/run.cjs"]
CMD ["--output","/evidence/result"]
