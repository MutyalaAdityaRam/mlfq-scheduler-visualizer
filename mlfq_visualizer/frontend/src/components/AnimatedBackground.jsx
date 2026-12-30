import React, { useEffect, useRef } from "react";

export default function AnimatedBackground({ isSimulating }) {
  const containerRef = useRef(null);
  const topRef = useRef(null);
  const bottomRef = useRef(null);

  useEffect(() => {
    let animationFrameId;
    let targetX = 0;
    let targetY = 0;
    let currentX = 0;
    let currentY = 0;
    let currentScroll = window.scrollY;
    let targetScroll = window.scrollY;

    const handleMouseMove = (e) => {
      targetX = (e.clientX / window.innerWidth - 0.5) * 2;
      targetY = (e.clientY / window.innerHeight - 0.5) * 2;
    };

    const handleScroll = () => {
      targetScroll = window.scrollY;
    };

    window.addEventListener("mousemove", handleMouseMove);
    window.addEventListener("scroll", handleScroll, { passive: true });

    const animate = () => {
      currentX += (targetX - currentX) * 0.05;
      currentY += (targetY - currentY) * 0.05;
      currentScroll += (targetScroll - currentScroll) * 0.08;

      const safeHueRotation = Math.sin(currentScroll * 0.0015) * 90 + 20;

      if (topRef.current) {
        topRef.current.style.transform = `translate3d(${currentX * 40}px, ${currentY * 40}px, 0)`;
        topRef.current.style.filter = `hue-rotate(${safeHueRotation}deg)`;
      }

      if (bottomRef.current) {
        bottomRef.current.style.transform = `translate3d(${-currentX * 30}px, ${-currentY * 30}px, 0)`;
        bottomRef.current.style.filter = `hue-rotate(${safeHueRotation}deg)`;
      }

      animationFrameId = requestAnimationFrame(animate);
    };

    animate();

    return () => {
      window.removeEventListener("mousemove", handleMouseMove);
      window.removeEventListener("scroll", handleScroll);
      cancelAnimationFrame(animationFrameId);
    };
  }, []);

  return (
    <>
      <style>
        {`
          @keyframes rotate-slow {
            from { transform: rotate(0deg); }
            to { transform: rotate(360deg); }
          }
          @keyframes rotate-slow-reverse {
            from { transform: rotate(360deg); }
            to { transform: rotate(0deg); }
          }
          .animate-spin-slow {
            animation: rotate-slow 45s linear infinite;
          }
          .animate-spin-slow-reverse {
            animation: rotate-slow-reverse 60s linear infinite;
          }
        `}
      </style>

      <div
        ref={containerRef}
        className="fixed inset-0 pointer-events-none overflow-hidden bg-[#020617] z-0"
      >
        <div className="absolute top-0 left-0 w-[80vw] h-[80vw] bg-teal-900/20 blur-[150px] -translate-x-1/4 -translate-y-1/4 rounded-full" />

        <div
          ref={topRef}
          className="absolute top-[8%] left-[8%] md:top-[15%] md:left-[20%]"
          style={{ willChange: "transform, filter" }}
        >
          <div
            style={{
              transform: isSimulating ? "scale(1.05)" : "scale(1)",
              transition: "transform 1.8s cubic-bezier(0.4, 0, 0.2, 1)"
            }}
          >
            <div className="animate-spin-slow">
              <div
                className="w-[300px] h-[300px] md:w-[450px] md:h-[450px] rounded-full"
                style={{
                  backgroundColor: "#020617",
                  boxShadow: `
                    inset -40px -40px 80px -20px rgba(6, 182, 212, 1),
                    inset -80px -80px 120px -40px rgba(59, 130, 246, 0.5),
                    0 0 40px rgba(6, 182, 212, 0.3)
                  `
                }}
              />
            </div>
          </div>
        </div>

        <div
          ref={bottomRef}
          className="absolute bottom-[8%] right-[8%] md:bottom-[15%] md:right-[20%]"
          style={{ willChange: "transform, filter" }}
        >
          <div
            style={{
              transform: isSimulating ? "scale(1.05)" : "scale(1)",
              transition: "transform 1.8s cubic-bezier(0.4, 0, 0.2, 1)"
            }}
          >
            <div className="animate-spin-slow-reverse">
              <div
                className="w-[350px] h-[350px] md:w-[500px] md:h-[500px] rounded-full"
                style={{
                  backgroundColor: "#020617",
                  boxShadow: `
                    inset 40px 40px 80px -20px rgba(20, 184, 166, 1),
                    inset 80px 80px 120px -40px rgba(16, 185, 129, 0.5),
                    0 0 40px rgba(20, 184, 166, 0.3)
                  `
                }}
              />
            </div>
          </div>
        </div>

        <div
          className="absolute inset-0 opacity-[0.015] mix-blend-overlay"
          style={{
            backgroundImage:
              'url("data:image/svg+xml,%3Csvg viewBox=%220 0 200 200%22 xmlns=%22http://www.w3.org/2000/svg%22%3E%3Cfilter id=%22noiseFilter%22%3E%3CfeTurbulence type=%22fractalNoise%22 baseFrequency=%220.65%22 numOctaves=%223%22 stitchTiles=%22stitch%22/%3E%3C/filter%3E%3Crect width=%22100%25%22 height=%22100%25%22 filter=%22url(%23noiseFilter)%22/%3E%3C/svg%3E")'
          }}
        />
      </div>
    </>
  );
}
