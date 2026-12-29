/* Gamma 04. Offline evaluation only. No input injection. */
#pragma once
static inline unsigned gamma04(const int f[20], unsigned permitidas) {
 if (f[8] <= 0) {
  if (f[7] <= 0) {
   if (f[5] <= 0) {
    if (f[3] <= 147) {
     if (f[0] <= 326) {
      if (f[3] <= 59) {
       if (f[16] <= 0) {
        if (f[3] <= 58) {
         if (f[11] <= 0) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       } else {
        if (f[0] <= 115) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (4u & ~permitidas) ? 0u : 4u;
        }
       }
      } else {
       if (f[3] <= 111) {
        if (f[9] <= 9) {
         return (2u & ~permitidas) ? 0u : 2u;
        } else {
         if (f[0] <= 31) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (2u & ~permitidas) ? 0u : 2u;
         }
        }
       } else {
        return (4u & ~permitidas) ? 0u : 4u;
       }
      }
     } else {
      if (f[11] <= 0) {
       return (4u & ~permitidas) ? 0u : 4u;
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     }
    } else {
     if (f[0] <= 238) {
      if (f[9] <= 39) {
       if (f[3] <= 208) {
        if (f[3] <= 187) {
         if (f[14] <= 6) {
          return (2u & ~permitidas) ? 0u : 2u;
         } else {
          return (2u & ~permitidas) ? 0u : 2u;
         }
        } else {
         if (f[1] <= 45160) {
          return (2u & ~permitidas) ? 0u : 2u;
         } else {
          return (2u & ~permitidas) ? 0u : 2u;
         }
        }
       } else {
        if (f[3] <= 239) {
         return (2u & ~permitidas) ? 0u : 2u;
        } else {
         if (f[0] <= 63) {
          return (2u & ~permitidas) ? 0u : 2u;
         } else {
          return (2u & ~permitidas) ? 0u : 2u;
         }
        }
       }
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     } else {
      return (2u & ~permitidas) ? 0u : 2u;
     }
    }
   } else {
    if (f[0] <= 48) {
     if (f[3] <= 183) {
      if (f[1] <= 22615) {
       return (1u & ~permitidas) ? 0u : 1u;
      } else {
       if (f[11] <= 0) {
        if (f[9] <= 23) {
         if (f[0] <= 13) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (1u & ~permitidas) ? 0u : 1u;
         }
        } else {
         return (1u & ~permitidas) ? 0u : 1u;
        }
       } else {
        if (f[14] <= 6) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       }
      }
     } else {
      if (f[3] <= 237) {
       if (f[3] <= 217) {
        return (1u & ~permitidas) ? 0u : 1u;
       } else {
        return (1u & ~permitidas) ? 0u : 1u;
       }
      } else {
       return (8u & ~permitidas) ? 0u : 8u;
      }
     }
    } else {
     if (f[1] <= 40830) {
      if (f[19] <= 20) {
       if (f[0] <= 82) {
        return (1u & ~permitidas) ? 0u : 1u;
       } else {
        if (f[1] <= 32985) {
         return (1u & ~permitidas) ? 0u : 1u;
        } else {
         return (1u & ~permitidas) ? 0u : 1u;
        }
       }
      } else {
       return (1u & ~permitidas) ? 0u : 1u;
      }
     } else {
      return (2u & ~permitidas) ? 0u : 2u;
     }
    }
   }
  } else {
   if (f[13] <= 0) {
    if (f[0] <= 55) {
     if (f[3] <= 77) {
      if (f[18] <= 0) {
       return (4u & ~permitidas) ? 0u : 4u;
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     } else {
      if (f[3] <= 164) {
       if (f[2] <= 60045) {
        return (4u & ~permitidas) ? 0u : 4u;
       } else {
        if (f[1] <= 44225) {
         return (4u & ~permitidas) ? 0u : 4u;
        } else {
         return (4u & ~permitidas) ? 0u : 4u;
        }
       }
      } else {
       return (4u & ~permitidas) ? 0u : 4u;
      }
     }
    } else {
     if (f[11] <= 0) {
      if (f[14] <= 6) {
       return (4u & ~permitidas) ? 0u : 4u;
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     } else {
      if (f[14] <= 7) {
       return (2u & ~permitidas) ? 0u : 2u;
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     }
    }
   } else {
    if (f[9] <= 15) {
     if (f[3] <= 62) {
      if (f[1] <= 26860) {
       return (8u & ~permitidas) ? 0u : 8u;
      } else {
       if (f[2] <= 56082) {
        if (f[2] <= 34057) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       } else {
        if (f[0] <= 10) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       }
      }
     } else {
      if (f[19] <= 6) {
       return (4u & ~permitidas) ? 0u : 4u;
      } else {
       return (8u & ~permitidas) ? 0u : 8u;
      }
     }
    } else {
     return (4u & ~permitidas) ? 0u : 4u;
    }
   }
  }
 } else {
  if (f[3] <= 149) {
   if (f[3] <= 55) {
    if (f[9] <= 6) {
     if (f[0] <= 123) {
      if (f[2] <= 79359) {
       if (f[14] <= 4) {
        if (f[0] <= 10) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       } else {
        if (f[14] <= 6) {
         if (f[19] <= 9) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        } else {
         if (f[0] <= 39) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        }
       }
      } else {
       return (8u & ~permitidas) ? 0u : 8u;
      }
     } else {
      return (8u & ~permitidas) ? 0u : 8u;
     }
    } else {
     if (f[1] <= 47670) {
      if (f[2] <= 68747) {
       if (f[19] <= 5) {
        return (8u & ~permitidas) ? 0u : 8u;
       } else {
        if (f[16] <= 0) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       }
      } else {
       return (8u & ~permitidas) ? 0u : 8u;
      }
     } else {
      return (8u & ~permitidas) ? 0u : 8u;
     }
    }
   } else {
    if (f[3] <= 87) {
     if (f[3] <= 60) {
      if (f[9] <= 8) {
       if (f[3] <= 57) {
        if (f[2] <= 67164) {
         if (f[2] <= 27588) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       } else {
        if (f[3] <= 58) {
         return (2u & ~permitidas) ? 0u : 2u;
        } else {
         if (f[2] <= 61064) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        }
       }
      } else {
       if (f[1] <= 43600) {
        return (8u & ~permitidas) ? 0u : 8u;
       } else {
        return (4u & ~permitidas) ? 0u : 4u;
       }
      }
     } else {
      if (f[3] <= 62) {
       if (f[3] <= 61) {
        if (f[2] <= 64673) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         return (4u & ~permitidas) ? 0u : 4u;
        }
       } else {
        return (4u & ~permitidas) ? 0u : 4u;
       }
      } else {
       if (f[3] <= 75) {
        if (f[14] <= 13) {
         if (f[0] <= 11) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        } else {
         return (8u & ~permitidas) ? 0u : 8u;
        }
       } else {
        return (8u & ~permitidas) ? 0u : 8u;
       }
      }
     }
    } else {
     if (f[0] <= 37) {
      if (f[2] <= 80929) {
       if (f[19] <= 6) {
        if (f[2] <= 56038) {
         return (8u & ~permitidas) ? 0u : 8u;
        } else {
         if (f[2] <= 64122) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        }
       } else {
        if (f[19] <= 15) {
         if (f[0] <= 21) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        } else {
         if (f[1] <= 37810) {
          return (8u & ~permitidas) ? 0u : 8u;
         } else {
          return (8u & ~permitidas) ? 0u : 8u;
         }
        }
       }
      } else {
       if (f[19] <= 8) {
        return (8u & ~permitidas) ? 0u : 8u;
       } else {
        return (8u & ~permitidas) ? 0u : 8u;
       }
      }
     } else {
      return (8u & ~permitidas) ? 0u : 8u;
     }
    }
   }
  } else {
   if (f[3] <= 222) {
    if (f[13] <= 0) {
     if (f[14] <= 10) {
      if (f[2] <= 52200) {
       return (2u & ~permitidas) ? 0u : 2u;
      } else {
       return (2u & ~permitidas) ? 0u : 2u;
      }
     } else {
      return (2u & ~permitidas) ? 0u : 2u;
     }
    } else {
     return (1u & ~permitidas) ? 0u : 1u;
    }
   } else {
    if (f[12] <= 0) {
     if (f[3] <= 238) {
      return (8u & ~permitidas) ? 0u : 8u;
     } else {
      if (f[0] <= 22) {
       if (f[3] <= 296) {
        return (8u & ~permitidas) ? 0u : 8u;
       } else {
        return (8u & ~permitidas) ? 0u : 8u;
       }
      } else {
       return (8u & ~permitidas) ? 0u : 8u;
      }
     }
    } else {
     return (2u & ~permitidas) ? 0u : 2u;
    }
   }
  }
 }
}
